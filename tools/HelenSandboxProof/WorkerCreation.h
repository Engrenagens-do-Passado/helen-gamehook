#pragma once
#include "WorkerProcess.h"
#include "ProcessAttributes.h"
#include <filesystem>
#include <string>
namespace helen::sandbox {
    /** @brief Creates a suspended process whose lifetime is owned by its job before returning to caller setup. */
    class WorkerCreation {
    public:
        /** @brief Takes job ownership; startup must reserve one additional attribute for atomic job assignment. */
        static WorkerProcess Create(NativeHandle job,const std::filesystem::path& image,std::wstring command,
            void* environment,const wchar_t* directory,ProcessAttributes& attributes);
    };
}
