#include "NumericStateCodec.h"
#include <windows.h>
#include <array>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Keeps exact protocol checks enabled in optimized fixture builds. */
void Require(bool value) { if (!value) { throw std::runtime_error("Numeric state codec assertion failed"); } }
/** @brief Tests the actual pack mapping against independent menu/native literals and malformed generic declarations. */
void Run(const char* path) {
    using namespace helen::script;
    std::ifstream stream(path);
    Require(static_cast<bool>(stream));
    const std::string json((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>());
    const auto codec = NumericStateCodec::Parse(json);
    const std::array<double,14> native{0,1,0,1,0,1,0,1,1,0,2,0,1920,1080};
    const std::vector<double> expectedMenu{0,1,0,1,0,1,0,1,0,0,2,0,1920,1080};
    Require(codec.Decode(native) == expectedMenu);
    Require(codec.DecodeField(2,0)==0 && codec.DecodeField(2,16)==5 && codec.DecodeField(8,1)==0);
    bool fieldRejected=false;
    try { (void)codec.DecodeField(14,0); } catch (const std::invalid_argument&) { fieldRejected=true; }
    Require(fieldRejected);
    const std::vector<double> canonical{0,1,1,1,0,1,0,1,1,0,2,0,1920,1080};
    Require(codec.Encode(expectedMenu) == canonical);
    Require(codec.RequireBaseline(native,expectedMenu) == canonical);
    auto stale = expectedMenu; stale[4] = 1;
    bool staleRejected = false;
    try { (void)codec.RequireBaseline(native,stale); } catch (const std::runtime_error&) { staleRejected = true; }
    Require(staleRejected);
    const std::array<int,5> samples{1,2,4,8,16};
    const std::array<int,5> menu{0,1,2,3,5};
    for (std::size_t index=0; index<samples.size(); ++index) {
        auto encoded = native; encoded[2] = samples[index]; encoded[8] = 0;
        const auto decoded = codec.Decode(encoded);
        Require(decoded[2] == menu[index] && decoded[8] == 1);
        Require(codec.Encode(decoded)[2] == samples[index]);
    }
    auto invalid = expectedMenu; invalid[2] = 4;
    bool rejected = false;
    try { (void)codec.Encode(invalid); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
    for (double value : {0.5,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN(),2147483648.0}) {
        auto bad = native; bad[12] = value;
        rejected = false;
        try { (void)codec.Decode(bad); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    auto badNative = native; badNative[2] = 3;
    rejected = false;
    try { (void)codec.Decode(badNative); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
    for (const std::string& malformed : {
        std::string(R"({"fields":[]})"),
        std::string(R"({"fields":[{"minimum":0,"maximum":1,"mapping":[]}]})"),
        std::string(R"({"fields":[{"minimum":0,"maximum":1,"mapping":[{"menu":2,"native":1}]}]})"),
        std::string(R"({"fields":[{"minimum":0,"maximum":1,"mapping":[{"menu":0,"native":1,"aliases":[2]},{"menu":1,"native":2}]}]})"),
        std::string(R"({"fields":[{"minimum":2,"maximum":1}]})"),
        std::string(R"({"fields":[{"minimum":0,"maximum":1,"mapping":[{"menu":0,"native":1},{"menu":1,"native":1}]}]})"),
        std::string(R"({"fields":[{"minimum":0,"maximum":1,"mapping":[{"menu":0,"native":1,"aliases":[1]}]}]})")}) {
        rejected = false;
        try { (void)NumericStateCodec::Parse(malformed); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    rejected = false;
    try { (void)codec.Decode(std::array<double,1>{0}); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
    rejected = false;
    try { (void)NumericStateCodec::Parse(std::string(65537,' ')); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
}
}
/** @brief Runs pure bounded mapping checks without a game, device, worker or mutation. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc==2); Run(argv[1]); std::cout << "NUMERIC_STATE_CODEC_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
