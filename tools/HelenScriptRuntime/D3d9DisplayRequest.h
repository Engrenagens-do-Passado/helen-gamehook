#pragma once
#include <stdexcept>

namespace helen::script {
/** @brief Bounded native display target; change flags must come from a separately validated complete graphics proposal. */
class D3d9DisplayRequest final {
public:
    /** @brief Positive target backbuffer/viewport width. */
    const int Width;
    /** @brief Positive target backbuffer/viewport height. */
    const int Height;
    /** @brief Exact engine mode argument, zero windowed or one fullscreen. */
    const int Fullscreen;
    /** @brief Required actual presentation synchronization after application. */
    const bool Vsync;
    /** @brief Encoded sample count, with one meaning no MSAA. */
    const int Samples;
    /** @brief Selected in the original validated proposal; still publishes policy if the preceding settings phase already produced the target value. */
    const bool UpdateVsync;
    /** @brief Requires sample capability checks and a reset even when dimensions and mode stay unchanged. */
    const bool UpdateSamples;
    /** @brief Rejects invalid native domains without querying a device or choosing fallback values. */
    D3d9DisplayRequest(int width,int height,int fullscreen,bool vsync,int samples,bool updateVsync,bool updateSamples)
        : Width(width),Height(height),Fullscreen(fullscreen),Vsync(vsync),Samples(samples),UpdateVsync(updateVsync),UpdateSamples(updateSamples) {
        if (Width<=0 || Height<=0 || (Fullscreen!=0 && Fullscreen!=1) || Samples<1 || Samples>16) {
            throw std::invalid_argument("Display request exceeds native value domains");
        }
    }
};
}
