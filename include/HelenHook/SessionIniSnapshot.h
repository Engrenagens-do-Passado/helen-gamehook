#pragma once
#include <string>
#include <utility>

namespace helen {
class SessionIniOverlay;
/** @brief Immutable native baseline issued by one session publisher; must not outlive that publisher or cross into worker messages. */
class SessionIniSnapshot final {
private:
    /** @brief Required issuing publisher identity prevents substitution between native resource owners. */
    const SessionIniOverlay& Owner;
    /** @brief Exact original bytes captured before evaluation; publication must never alter this file. */
    const std::string OriginalBytes;
    /** @brief Exact session bytes captured before evaluation; newer edits invalidate this snapshot. */
    const std::string OverlayBytes;
    friend class SessionIniOverlay;
    /** @brief Only the owning publisher can issue a baseline from files it has actually captured. */
    SessionIniSnapshot(const SessionIniOverlay& owner, std::string original, std::string overlay)
        : Owner(owner), OriginalBytes(std::move(original)), OverlayBytes(std::move(overlay)) {}
public:
    /** @brief Borrows native-only captured content for approved field parsing; no path or mutation authority is exposed. */
    const std::string& Content() const noexcept { return OverlayBytes; }
};
}
