#include "LiveWorkerClient.h"
#include <windows.h>
#include <cstdio>
#include <stdexcept>

/** @brief Enters only the authenticated restricted live worker loop; never loads source from files or exposes OS functions to scripts. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 2) { throw std::invalid_argument("Live worker requires one authenticated descriptor"); }
        return helen::script::LiveWorkerClient::Run(arguments[1]);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"LIVE_WORKER_FAILURE: %s\n",error.what());
        return 1;
    }
}
