#pragma once
#include "WorkerProcess.h"
#include <string>

namespace helen::script {
class PinnedWorkerImage;
/** @brief Launches only a pinned approved image using an already prepared container identity and file permissions. */
class PreparedWorkerLauncher final {
public:
    /** @brief Creates a suspended LPAC worker without profile/ACL changes; the caller must retain image and SID ownership through worker exit. */
    static sandbox::WorkerProcess Launch(const PinnedWorkerImage& image, PSID container, const std::wstring& argument);
};
}
