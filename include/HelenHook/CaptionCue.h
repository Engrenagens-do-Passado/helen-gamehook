#pragma once

#include <HelenHook/CaptionSpeaker.h>
#include <chrono>
#include <optional>
#include <string>

namespace helen {
    /** @brief Semantic channel from localized_cue, independent of voice and speaker attribution. */
    enum class CaptionKind {
        /** @brief Unmarked dialogue, including speech with multiple possible playback channels. */
        Dialogue,
        /** @brief A transmission explicitly associated with a radio action. */
        Radio,
        /** @brief An internal line marked as a thought by the source. */
        Thought,
        /** @brief A non-speech caption whose wording describes the sound. */
        Sound
    };

    /** @brief One authored display interval, independent of the duration of an audio sample. */
    struct CaptionCue {
        /** @brief First visible instant on the source playback clock. */
        std::chrono::milliseconds Start;
        /** @brief First hidden instant, strictly after Start. */
        std::chrono::milliseconds End;
        /** @brief Localized dialogue or sound description, with any authored line breaks. */
        std::wstring Text;
        /** @brief Absent for environmental sounds and speakers whose identity is unknown. */
        std::optional<CaptionSpeaker> Speaker;
        /** @brief Existing in-memory dialogue cues are unmarked. Database cues must provide a valid channel. */
        CaptionKind Kind = CaptionKind::Dialogue;
        /** @brief Sole matching catalog export for triggered speech. A shared HUD key loses its attribution. */
        std::optional<std::wstring> CatalogEvent = std::nullopt;

        /** @brief Return one printable log token, never a guessed engine event or a multiline identifier. */
        const wchar_t* CatalogKey() const noexcept {
            if (CatalogEvent && !CatalogEvent->empty()) {
                for (wchar_t unit : *CatalogEvent) {
                    if (unit < 33 || unit > 126) { return L"ambiguous"; }
                }
                return CatalogEvent->c_str();
            }
            return L"ambiguous";
        }
    };
}
