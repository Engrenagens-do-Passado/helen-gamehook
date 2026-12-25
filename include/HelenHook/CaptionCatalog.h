#pragma once
#include <HelenHook/CaptionCue.h>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace helen {
    /** @brief Immutable event tracks prepared before playback from a versioned HelenCaptions database. */
    class CaptionCatalog final {
    public:
        /** @brief Ordered, possibly overlapping display intervals grouped by source event. */
        using Tracks = std::map<std::wstring, std::vector<CaptionCue>>;

        /** @brief Validate the game and build, then load only timed lines in the requested language. */
        static Tracks ReadTimed(const std::filesystem::path& file, const char* game, const char* build, const char* locale);

        /** @brief Load lines whose lifetime ends when the host withdraws the event. Entries without a start remain unpublished. */
        static Tracks ReadTriggered(const std::filesystem::path& file, const char* game, const char* build, const char* locale);

    private:
        /** @brief Share schema validation, localization and speaker decoding across both clock models. */
        static Tracks Read(const std::filesystem::path& file, const char* game, const char* build, const char* locale, bool triggered);
    };
}
