#pragma once
#include <windows.h>
#include <stdexcept>

namespace helen::script {
/** @brief Immutable native file exports for host-approved IO; no worker API or global routing bypass is exposed. */
class NativeFileApi final {
public:
    /** @brief Opens trusted native paths without the executable's redirected import. */
    const decltype(&::CreateFileW) Open;
    /** @brief Reads owned native handles without virtual-file or route re-entry. */
    const decltype(&::ReadFile) Read;
    /** @brief Writes an exclusively owned original handle without game-write redirection. */
    const decltype(&::WriteFile) Write;
    /** @brief Inspects physical identity through the same owned native handle. */
    const decltype(&::GetFileInformationByHandle) Info;
    /** @brief Queries native length without virtual-file size substitution. */
    const decltype(&::GetFileSizeEx) Size;
    /** @brief Moves the owned native handle cursor without virtual-file interception. */
    const decltype(&::SetFilePointerEx) Seek;
    /** @brief Closes native-owned handles without routing handle lookup or locking. */
    const decltype(&::CloseHandle) Close;
    /** @brief Inspects original path existence without session attribute redirection. */
    const decltype(&::GetFileAttributesW) Attributes;
    /** @brief Truncates only the exclusively owned native file after the verified byte write. */
    const decltype(&::SetEndOfFile) Truncate;
    /** @brief Requests native durable flushing before readback verification. */
    const decltype(&::FlushFileBuffers) Flush;
    /** @brief Deletes an owned recovery record by its retained handle, never by an unchecked replacement pathname. */
    const decltype(&::SetFileInformationByHandle) SetInformation;
    /** @brief Obtains the opened object's normalized long path to reject alternate persistent claim spellings. */
    const decltype(&::GetFinalPathNameByHandleW) FinalPath;
    /** @brief Resolves the required table once, failing initialization if any export is unavailable. */
    static const NativeFileApi& Get() {
        static const NativeFileApi api;
        return api;
    }
private:
    /** @brief Captures immutable kernel exports before a trusted operation owns file handles or routing locks. */
    NativeFileApi()
        : Open(Resolve<decltype(&::CreateFileW)>("CreateFileW")),
          Read(Resolve<decltype(&::ReadFile)>("ReadFile")),
          Write(Resolve<decltype(&::WriteFile)>("WriteFile")),
          Info(Resolve<decltype(&::GetFileInformationByHandle)>("GetFileInformationByHandle")),
          Size(Resolve<decltype(&::GetFileSizeEx)>("GetFileSizeEx")),
          Seek(Resolve<decltype(&::SetFilePointerEx)>("SetFilePointerEx")),
          Close(Resolve<decltype(&::CloseHandle)>("CloseHandle")),
          Attributes(Resolve<decltype(&::GetFileAttributesW)>("GetFileAttributesW")),
          Truncate(Resolve<decltype(&::SetEndOfFile)>("SetEndOfFile")),
          Flush(Resolve<decltype(&::FlushFileBuffers)>("FlushFileBuffers")),
          SetInformation(Resolve<decltype(&::SetFileInformationByHandle)>("SetFileInformationByHandle")),
          FinalPath(Resolve<decltype(&::GetFinalPathNameByHandleW)>("GetFinalPathNameByHandleW")) {}
    /** @brief Resolves only a compile-time named native dependency and never accepts worker-selected exports. */
    template<typename Function>
    static Function Resolve(const char* name) {
        const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
        const FARPROC address = kernel ? GetProcAddress(kernel, name) : nullptr;
        if (!address) { throw std::runtime_error("Required native file export unavailable"); }
        return reinterpret_cast<Function>(address);
    }
};
}
