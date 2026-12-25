#pragma once
#include <d3d9.h>

namespace helen {
/** @brief Native VSync operation for a required borrowed device; caller owns device lifetime and thread affinity, while the existing hook registry retains policy authority. */
class D3d9VsyncBinding final {
private:
    /** @brief Required device identity must remain alive and owned by the caller throughout each operation; no COM resource is retained across reset. */
    IDirect3DDevice9& Device;
public:
    /** @brief Borrows an already validated native device without accessing it, installing hooks or changing policy. */
    explicit D3d9VsyncBinding(IDirect3DDevice9& device) noexcept;
    /** @brief Requires active registered idle-device override authority without mutation; publication rechecks because this is not a reservation. */
    void RequireReady() const;
    /** @brief Reads the actual operational device's primary presentation interval; only immediate, default and one-interval states belong to this Boolean control. */
    bool ReadEnabled() const;
    /** @brief Publishes ForceOn/ForceOff through the existing registered-device service; never resets or claims actual presentation changed. */
    void Publish(bool enabled) const;
    /** @brief Requires actual post-reset interval to match the requested Boolean; mismatch throws and the enclosing transaction must not publish success. */
    void Verify(bool enabled) const;
};
}
