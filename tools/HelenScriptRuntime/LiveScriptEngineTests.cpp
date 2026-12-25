#include "LiveScriptEngine.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <array>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
/** @brief Exercises retained interpreter state and terminal rejection against real QuickJS, with no game or mock evaluator. */
class LiveScriptEngineTests final {
public:
    /** @brief Reports the exact violated contract to the console test runner. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }

    /** @brief Gives each bounded test invocation its own explicit absolute deadline. */
    static std::chrono::steady_clock::time_point Deadline() {
        return std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
    }

    /** @brief Requires invalid source/evaluation to fail and remain unusable, including after partially successful initialization. */
    static void Reject(std::string_view source, const char* diagnostic = "") {
        helen::script::LiveScriptEngine engine;
        bool rejected = false;
        try {
            engine.Initialize(source, Deadline());
            (void)engine.Dispatch(1, {}, Deadline());
        } catch (const std::exception& error) {
            rejected = std::string(error.what()).find(diagnostic) != std::string::npos;
        }
        Require(rejected, "Invalid live script accepted or expected diagnostic missing");
        bool terminal = false;
        try { (void)engine.Dispatch(1, {}, Deadline()); }
        catch (const std::exception&) { terminal = true; }
        Require(terminal, "Failed interpreter was reused");
    }

    /** @brief Checks initialization-once, retained state, immutable inputs and absence of OS/native authority. */
    static void Lifecycle() {
        helen::script::LiveScriptEngine engine;
        engine.Initialize("let n=0; helen.onEvent((id,v)=>[id,v[0],++n]);", Deadline());
        const std::array<double, 1> input{4.0};
        Require(engine.Dispatch(7, input, Deadline()) == std::vector<double>({7, 4, 1}), "First event lost its input");
        Require(engine.Dispatch(7, input, Deadline()) == std::vector<double>({7, 4, 2}), "Script was reevaluated instead of retaining state");
        helen::script::LiveScriptEngine surface;
        surface.Initialize("helen.onEvent((id,v)=>[Object.isFrozen(v) && "
            "!Object.isExtensible(helen) && typeof process==='undefined' && typeof require==='undefined' && "
            "typeof std==='undefined' && typeof os==='undefined' && typeof helen.write==='undefined' ? 1 : 0]);", Deadline());
        Require(surface.Dispatch(1, {}, Deadline()) == std::vector<double>({1}), "Live interpreter exposes unexpected authority or mutable input");
        bool repeated = false;
        try { engine.Initialize("helen.onEvent(()=>[0]);", Deadline()); }
        catch (const std::exception&) { repeated = true; }
        Require(repeated, "Second initialization accepted");
        bool terminal = false;
        try { (void)engine.Dispatch(7, input, Deadline()); }
        catch (const std::exception&) { terminal = true; }
        Require(terminal, "Reinitialization failure did not close the lifecycle");
    }

    /** @brief Validates malformed source, callbacks, dense numeric results, async rejection and loop interruption. */
    static void Rejections() {
        Reject("");
        Reject(std::string(65537, ' '));
        Reject(std::string("a\0b", 3));
        Reject(std::string("\xc0\xaf", 2), "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xed\xa0\x80", "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xf0\x9f\x94", "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xf4\x90\x80\x80", "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xe0\x80\x80", "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xf0\x80\x80\x80", "UTF-8");
        Reject("helen.onEvent(()=>[]); // \xc3x", "UTF-8");
        Reject("1;");
        Reject("helen.onEvent(1);");
        Reject("helen.onEvent(()=>[]); helen.onEvent(()=>[]);");
        Reject("helen.onEvent(()=>[]); try { helen.onEvent(()=>[]); } catch(e) {}");
        Reject("helen.onEvent(()=>{helen.onEvent(()=>[]); return [];});");
        Reject("helen.onEvent(()=>{try {helen.onEvent(()=>[]);} catch(e){} return [];});");
        Reject("'use strict'; helen.onEvent=()=>{};");
        Reject("helen.onEvent(()=>1);");
        Reject("helen.onEvent(()=>['4']);");
        Reject("helen.onEvent(()=>[NaN]);");
        Reject("helen.onEvent(()=>[Infinity]);");
        Reject("helen.onEvent(()=>[4n]);");
        Reject("helen.onEvent(()=>Array(1));");
        Reject("Array.prototype[0]=4; helen.onEvent(()=>Array(1));");
        Reject("helen.onEvent(()=>Array(65).fill(1));");
        Reject("helen.onEvent(()=>[{valueOf(){throw Error('coerced');}}]);", "finite primitive");
        Reject("helen.onEvent(()=>new Proxy([1],{}));");
        Reject("helen.onEvent(()=>Object.defineProperty([], '0', {get(){while(true){}}}));");
        Reject("helen.onEvent(async()=>[1]);");
        Reject("Promise.resolve().then(()=>1); helen.onEvent(()=>[]);");
        Reject("helen.onEvent(()=>{Promise.resolve().then(()=>1); return [];});");
        Reject("helen.onEvent(()=>{throw Error('event failed');});", "event-completion");
        Reject("while(true){}", "interrupted");
        Reject("helen.onEvent(()=>{while(true){}});", "interrupted");
        Reject("helen.onEvent(()=>{const blocks=[]; while(true){blocks.push(new ArrayBuffer(1048576));}});");
        Reject("helen.onEvent(function recurse(){return recurse();});");
        Reject("'use strict'; helen.onEvent((id,v)=>{v[0]=3; return v;});");
    }

    /** @brief Refuses invalid native events, expired deadlines and foreign-thread interpreter entry. */
    static void NativeInputs() {
        helen::script::LiveScriptEngine unopened;
        bool earlyRejected = false;
        try { (void)unopened.Dispatch(1, {}, Deadline()); }
        catch (const std::exception&) { earlyRejected = true; }
        Require(earlyRejected, "Dispatch before initialization accepted");
        helen::script::LiveScriptEngine expired;
        bool expiredRejected = false;
        try { expired.Initialize("helen.onEvent(()=>[]);", std::chrono::steady_clock::now()); }
        catch (const std::exception&) { expiredRejected = true; }
        Require(expiredRejected, "Expired initialization accepted");
        helen::script::LiveScriptEngine boundary;
        boundary.Initialize("helen.onEvent((id,v)=>id===4294967295?v:[]);", Deadline());
        const std::vector<double> maximum(64, std::numeric_limits<double>::max());
        Require(boundary.Dispatch(4294967295u, maximum, Deadline()) == maximum, "Valid event/finite-vector boundary rejected");
        for (const double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
            helen::script::LiveScriptEngine engine;
            engine.Initialize("helen.onEvent((id,v)=>v);", Deadline());
            bool rejected = false;
            const std::array<double, 1> input{value};
            try { (void)engine.Dispatch(1, input, Deadline()); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Nonfinite native event accepted");
        }
        for (unsigned mode = 0; mode < 3; ++mode) {
            helen::script::LiveScriptEngine engine;
            engine.Initialize("helen.onEvent((id,v)=>v);", Deadline());
            const std::vector<double> input(mode == 1 ? 65 : 0, 1.0);
            bool rejected = false;
            try { (void)engine.Dispatch(mode == 0 ? 0 : 1, input, mode == 2 ? std::chrono::steady_clock::now() : Deadline()); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Invalid event ID, length or expired deadline accepted");
        }
        helen::script::LiveScriptEngine owner;
        bool foreignRejected = false;
        std::thread foreign([&owner, &foreignRejected]() {
            try { owner.Initialize("helen.onEvent(()=>[]);", Deadline()); }
            catch (const std::exception&) { foreignRejected = true; }
        });
        foreign.join();
        Require(foreignRejected, "Foreign-thread interpreter entry accepted");
        owner.Initialize("helen.onEvent(()=>[]);", Deadline());
        Require(owner.Dispatch(1, {}, Deadline()).empty(), "Foreign rejection damaged untouched owner state");
    }

    /** @brief Loads the real newly compiled Batman bundle and evaluates multiple policy operations in one interpreter. */
    static void Pack(const char* path) {
        std::ifstream stream(path, std::ios::binary);
        if (!stream) { throw std::runtime_error("Policy fixture bundle cannot be read"); }
        std::string source((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        source += "\nhelen.onEvent((id,v)=>id===1 ? [BatmanPolicy.SubtitlePolicy.Scale(v[0]),BatmanPolicy.SubtitlePolicy.FontSize(v[0])] : [BatmanPolicy.GraphicsPolicy.Encode(v[0],v[1])]);";
        helen::script::LiveScriptEngine engine;
        engine.Initialize(source, Deadline());
        const std::array<double, 6> scales{1, 1.5, 2, 4, 6, 8};
        for (unsigned state = 0; state < 6; ++state) {
            const std::array<double, 1> input{static_cast<double>(state)};
            Require(engine.Dispatch(1, input, Deadline()) == std::vector<double>({scales[state], static_cast<double>(state + 5)}),
                "Actual Batman subtitle policy differs in QuickJS");
        }
        const std::array<double, 2> samples{2, 5};
        Require(engine.Dispatch(2, samples, Deadline()) == std::vector<double>({16}), "Actual Batman graphics policy differs in QuickJS");
    }
};
}

/** @brief Runs trusted interpreter fixtures with console-only failures; optional input is a locally compiled policy bundle. */
int main(int count, char** arguments) {
#ifdef _WIN32
    SetErrorMode(0x8003);
#endif
    try {
        LiveScriptEngineTests::Lifecycle();
        LiveScriptEngineTests::Rejections();
        LiveScriptEngineTests::NativeInputs();
        if (count == 2) { LiveScriptEngineTests::Pack(arguments[1]); }
        else if (count != 1) { throw std::invalid_argument("Expected at most one compiled policy bundle path"); }
        std::puts("{\"suite\":\"LiveScriptEngine\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "LIVE_ENGINE_FAILURE: %s\n", error.what());
        return 1;
    }
}
