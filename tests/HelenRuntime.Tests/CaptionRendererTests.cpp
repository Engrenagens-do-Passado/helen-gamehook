#include <HelenHook/CaptionRenderer.h>
#include <array>
#include <functional>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <objbase.h>

namespace {
    using namespace std::chrono_literals;
    static_assert(!std::is_copy_constructible_v<helen::CaptionRenderer>);
    static_assert(!std::is_move_constructible_v<helen::CaptionRenderer>);

    /** @brief Reports the failed presentation guarantee even in release builds. */
    void Expect(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }

    /** @brief Exercises the first overlap in Asylum movie 106 using synthetic Portuguese text. */
    void CheckOverlap() {
        const std::array<helen::CaptionCue, 2> cues{{
            {6000ms, 7400ms, L"Precisamos sair.", helen::CaptionSpeaker{L"BATMAN", 0x66CCFF}},
            {6826ms, 17749ms, L"J\u00e1 estou a caminho.", helen::CaptionSpeaker{L"GORDON", 0xFFCC66}}
        }};
        helen::CaptionStyle style{L"Segoe UI", 32.0, 0.8, true};
        helen::CaptionRenderer renderer(800, 400);
        Expect(!renderer.Render(cues, 5999ms, style), "Early caption");
        const auto first = renderer.Render(cues, 6000ms, style).value();
        const auto both = renderer.Render(cues, 6826ms, style).value();
        const auto second = renderer.Render(cues, 7400ms, style).value();
        Expect(both.Height > first.Height && both.Height > second.Height, "Concurrent lines were lost");
        Expect(!renderer.Render(cues, 17749ms, style), "Stale caption");
        Expect(renderer.Render(cues, 6826ms, style).value().Pixels == both.Pixels,
            "Seeking back changed the displayed lines");
        bool blue = false;
        bool amber = false;
        for (std::uint32_t pixel : both.Pixels) {
            const int red = (pixel >> 16) & 255;
            const int low = pixel & 255;
            blue |= low > red + 60;
            amber |= red > low + 60;
        }
        Expect(blue && amber, "Missing speaker colors");
        style.SpeakerColors = false;
        const auto mono = renderer.Render(cues, 6826ms, style).value();
        for (std::uint32_t pixel : mono.Pixels) {
            Expect((pixel & 255) == ((pixel >> 16) & 255), "Color remained enabled");
        }
        auto anonymous = cues;
        anonymous[0].Speaker.reset();
        anonymous[1].Speaker.reset();
        Expect(renderer.Render(anonymous, 6826ms, style).value().Pixels != mono.Pixels,
            "Disabling color removed speaker labels");
        style.BackgroundOpacity = 0;
        style.FontPixels = 22;
        const helen::CaptionFrame reduced = renderer.Render(anonymous, 6000ms, style).value();
        helen::CaptionRenderer reference(800, 400);
        Expect(reduced.Pixels == reference.Render(anonymous, 6000ms, style).value().Pixels,
            "Previous lines or opaque background leaked into a smaller transparent caption");
        Expect(reduced.Height < first.Height && reduced.Pixels.size() == reduced.Width * reduced.Height,
            "Reused target leaked unused rows");
    }

    /** @brief Verifies wrapping and rejects clipped or malformed content before it reaches a game. */
    void CheckLayout() {
        const helen::CaptionStyle style{L"Segoe UI", 28.0, 0.0, true};
        std::array<helen::CaptionCue, 1> cues{{
            {0ms, 1s, L"[Passos no corredor \u00e0 esquerda]", std::nullopt}
        }};
        helen::CaptionRenderer renderer(200, 400);
        const auto wide = helen::CaptionRenderer(800, 400).Render(cues, 0ms, style).value();
        const auto narrow = renderer.Render(cues, 0ms, style).value();
        Expect(narrow.Height > wide.Height && narrow.Width <= 200, "Caption did not wrap");
        Expect(narrow.Pixels.size() == narrow.Width * narrow.Height && narrow.Pixels.front() == 0,
            "Invalid transparent surface");
        bool overflow = false;
        helen::CaptionStyle oversized = style;
        oversized.FontPixels = 160;
        try { renderer.Render(cues, 0ms, oversized); }
        catch (const std::length_error&) { overflow = true; }
        Expect(overflow, "Clipped a caption silently");
        cues[0].End = 0ms;
        bool invalid = false;
        try { renderer.Render(cues, 0ms, style); }
        catch (const std::invalid_argument&) { invalid = true; }
        Expect(invalid, "Empty interval accepted");
        cues[0].End = 1s;
        Expect(renderer.Render(cues, 0ms, style).value().Pixels == narrow.Pixels,
            "Rejected input invalidated the next panel");
    }

    /** @brief Records whether the renderer rejected a call from outside its COM thread. */
    void RenderOnForeignThread(helen::CaptionRenderer& renderer, bool& rejected) {
        try { renderer.Render({}, 0ms, {L"Segoe UI", 30, 0.75, true}); }
        catch (const std::logic_error&) { rejected = true; }
    }

    /** @brief Rejects foreign threads before they can access any single-threaded graphics resource. */
    void CheckOwnership() {
        helen::CaptionRenderer renderer(640, 300);
        bool rejected = false;
        std::thread other(RenderOnForeignThread, std::ref(renderer), std::ref(rejected));
        other.join();
        Expect(rejected, "Renderer accepted calls from another thread");
    }
}

/** @brief Runs offscreen rendering on the test thread and balances its COM apartment. */
void RunCaptionRendererTests() {
    const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(result)) { throw std::runtime_error("Cannot initialize COM for caption tests"); }
    try {
        CheckOverlap();
        CheckLayout();
        CheckOwnership();
    } catch (...) {
        CoUninitialize();
        throw;
    }
    CoUninitialize();
}
