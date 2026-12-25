#pragma once
#include <windows.h>
#include <string>

namespace helen::script {
#ifdef HELEN_PROTON_WORKER
/** @brief Approved digest of the sealed Linux worker executed by the launch broker. */
using LiveWorkerPrincipal = std::string;
#else
/** @brief Borrowed Windows identity kept alive by the installed container SID owner. */
using LiveWorkerPrincipal = PSID;
#endif
}
