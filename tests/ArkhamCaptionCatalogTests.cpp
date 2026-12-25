#include <HelenHook/CaptionCatalog.h>
#include <HelenHook/ArkhamCaptionStyle.h>
#include <HelenHook/CaptionRenderer.h>
#include <windows.h>
#include <objbase.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
    /** @brief Verify the separate USM clock, locale-specific intervals and the first rendered phrase. */
    void CheckMovies(const wchar_t* file, const char* game, const char* build, const char* locale,
                     std::size_t movies, std::size_t count, helen::CaptionRenderer& renderer) {
        const auto tracks = helen::CaptionCatalog::ReadTimed(file, game, build, locale);
        if (tracks.size() != movies) { throw std::runtime_error("USM track count mismatch"); }
        std::size_t total = 0;
        for (const auto& [id, lines] : tracks) {
            if (!id.starts_with(L"movie:") || lines.empty()) { throw std::runtime_error("Invalid movie event"); }
            total += lines.size();
            if (std::string_view(game) == "batman-arkham-city") {
                for (const auto& line : lines) {
                    if (line.Text.find(L"@TVMOVIE.") != std::wstring::npos ||
                        line.Text.find(L"@PDLC.") != std::wstring::npos) {
                        throw std::runtime_error("Unresolved City USM reference");
                    }
                    if ((id.starts_with(L"movie:TV_") || id == L"movie:PDLC_Intro_JKTV") && !line.Speaker) {
                        throw std::runtime_error("Missing City television speaker");
                    }
                }
            }
            const auto& first = lines.front();
            const helen::CaptionStyle style = helen::ArkhamCaptionStyle(2, 3, 1, 1).AtHeight(720);
            const std::span<const helen::CaptionCue> one(&first, 1);
            if (!renderer.Render(one, first.Start, style) || renderer.Render(one, first.End, style)) {
                throw std::runtime_error("USM boundary mismatch");
            }
        }
        if (total != count) { throw std::runtime_error("USM line count mismatch"); }
        std::cout << game << " " << locale << " " << movies << " USM tracks, " << total << " timed cues\n";
    }

    /** @brief Exercise all additional locale tracks independently of English and Portuguese speaker rules. */
    void CheckLanguages(const wchar_t* file, const char* game, const char* build, std::size_t movies,
                        const std::array<std::size_t, 9>& dialogueCounts,
                        const std::array<std::size_t, 9>& movieCounts, helen::CaptionRenderer& renderer,
                        bool voiceOnly = false) {
        constexpr std::array locales{"fr", "it", "de", "es-ES", "es-419", "pl", "ru", "ja", "ko"};
        for (std::size_t index = 0; index < locales.size(); ++index) {
            const char* locale = locales[index];
            const auto tracks = helen::CaptionCatalog::ReadTriggered(file, game, build, locale);
            std::size_t count = 0;
            for (const auto& [id, cues] : tracks) {
                if (!id.starts_with(L"dialogue:") || cues.empty()) { throw std::runtime_error("Invalid dialogue event"); }
                for (const auto& cue : cues) {
                    if (voiceOnly && cue.Speaker) { throw std::runtime_error("Unexpected voice credit"); }
                }
                count += cues.size();
            }
            if (count != dialogueCounts[index]) {
                throw std::runtime_error(std::string(game) + " unexpected dialogue count for " + locale);
            }
            CheckMovies(file, game, build, locale, movies, movieCounts[index], renderer);
        }
    }

    /** @brief Verify one imported localization, including delayed lines, identity colors and real panel pixels. */
    void CheckCatalog(const wchar_t* file, const char* game, const char* build, const char* locale,
                      std::size_t expected, std::size_t delayed, helen::CaptionRenderer& renderer,
                      bool voiceOnly = false) {
        const auto tracks = helen::CaptionCatalog::ReadTriggered(file, game, build, locale);
        const std::wstring_view joker = std::string_view(locale) == "pt-BR" ? L"Coringa" : L"Joker";
        std::size_t total = 0;
        std::size_t offsets = 0;
        bool batmanSeen = false;
        bool jokerSeen = false;
        for (const auto& [id, lines] : tracks) {
            if (!id.starts_with(L"dialogue:") || lines.empty()) { throw std::runtime_error("Unexpected event"); }
            std::chrono::milliseconds previous(-1);
            for (const auto& line : lines) {
                if (line.Start <= previous || line.End != std::chrono::milliseconds::max() || line.Text.empty()) {
                    throw std::runtime_error("Bad speech timing");
                }
                previous = line.Start;
                ++total;
                if (line.Start.count() > 0) { ++offsets; }
                if (voiceOnly && line.Speaker) { throw std::runtime_error("Voice type became a speaker"); }
                if (!line.Speaker) { continue; }
                const bool batman = line.Speaker->Name == L"Batman";
                if ((!batman || batmanSeen) && (line.Speaker->Name != joker || jokerSeen)) { continue; }
                const unsigned rgb = batman ? 0x83ceff : 0xb5ed80;
                if (line.Speaker->Rgb != rgb) { throw std::runtime_error("Unexpected speaker color"); }
                const std::span<const helen::CaptionCue> one(&line, 1);
                helen::CaptionStyle style = helen::ArkhamCaptionStyle(3, 3, 1, 1).AtHeight(720);
                const auto frame = renderer.Render(one, line.Start, style).value();
                style.SpeakerNames = false;
                const auto anonymous = renderer.Render(one, line.Start, style).value();
                if (frame.Pixels == anonymous.Pixels ||
                    std::find(frame.Pixels.begin(), frame.Pixels.end(), 0xff000000u | rgb) == frame.Pixels.end()) {
                    throw std::runtime_error("Missing colored speaker pixels");
                }
                if (batman) { batmanSeen = true; } else { jokerSeen = true; }
            }
        }
        if (total != expected || offsets != delayed || (!voiceOnly && (!batmanSeen || !jokerSeen))) {
            throw std::runtime_error("Coverage or localization mismatch");
        }
        if (voiceOnly) {
            const auto& sample = tracks.at(L"dialogue:Ace.upk#2498");
            helen::CaptionStyle style = helen::ArkhamCaptionStyle(3, 3, 1, 1).AtHeight(720);
            const auto frame = renderer.Render(sample, std::chrono::milliseconds(0), style).value();
            style.SpeakerNames = false;
            if (sample.size() != 1 || frame.Pixels != renderer.Render(sample, std::chrono::milliseconds(0), style).value().Pixels) {
                throw std::runtime_error("Uncredited Knight preview changed with speaker toggle");
            }
            std::cout << game << " " << locale << " " << total << " cues, uncredited sample rendered\n";
            return;
        }
        std::cout << game << " " << locale << " " << total << " cues, " << offsets << " delayed, both labels rendered\n";
    }
}

/** @brief Exercise the native catalog reader and renderer offline with the original Steam import databases. */
int wmain(int argc, wchar_t** argv) {
    const bool accessible = argc == 5 && std::wstring_view(argv[4]) == L"--accessible";
    const bool multilingual = accessible || (argc == 5 && std::wstring_view(argv[4]) == L"--multilingual");
    const bool movies = multilingual || (argc == 5 && std::wstring_view(argv[4]) == L"--movies");
    if ((argc != 4 && !movies) || FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) { return 2; }
    int status = 0;
    try {
        helen::CaptionRenderer renderer(1280, 480);
        if (multilingual) {
            CheckLanguages(argv[1], "batman-arkham-origins", "steam-243683", 38,
                {21014, 20962, 21012, 20890, 20885, 20915, 20883, 20366, 20715},
                {354, 349, 349, 349, 349, 349, 349, 345, 346}, renderer);
            CheckLanguages(argv[2], "batman-arkham-city", "steam-3718300", 9,
                {15536, 15292, 15718, 15449, 15450, 15283, 15452, 14779, 15097},
                {71, 69, 70, 69, 69, 68, 70, 67, 68}, renderer);
            CheckLanguages(argv[3], "batman-arkham-knight", "steam-13250859", 4,
                {75446, 75468, 75384, 75460, 75434, 75380, 75377, 75753, 75381},
                {42, 42, 42, 42, 42, 42, 42, 42, 42}, renderer, accessible);
        }
        CheckCatalog(argv[1], "batman-arkham-origins", "steam-243683", "pt-BR", 20955, 237, renderer);
        CheckCatalog(argv[1], "batman-arkham-origins", "steam-243683", "en", 20992, 258, renderer);
        CheckCatalog(argv[2], "batman-arkham-city", "steam-3718300", "pt-BR", 15410, 631, renderer);
        CheckCatalog(argv[2], "batman-arkham-city", "steam-3718300", "en", 15316, 537, renderer);
        CheckCatalog(argv[3], "batman-arkham-knight", "steam-13250859", "pt-BR", 75388, 0, renderer, accessible);
        CheckCatalog(argv[3], "batman-arkham-knight", "steam-13250859", "en", 75464, 0, renderer, accessible);
        if (movies) {
            CheckMovies(argv[1], "batman-arkham-origins", "steam-243683", "pt-BR", 38, 349, renderer);
            CheckMovies(argv[1], "batman-arkham-origins", "steam-243683", "en", 38, 352, renderer);
            CheckMovies(argv[2], "batman-arkham-city", "steam-3718300", "pt-BR", 9, 69, renderer);
            CheckMovies(argv[2], "batman-arkham-city", "steam-3718300", "en", 9, 70, renderer);
            CheckMovies(argv[3], "batman-arkham-knight", "steam-13250859", "pt-BR", 4, 42, renderer);
            CheckMovies(argv[3], "batman-arkham-knight", "steam-13250859", "en", 4, 42, renderer);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CoUninitialize();
    return status;
}
