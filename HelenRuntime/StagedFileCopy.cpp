#include <HelenHook/StagedFileCopy.h>
#include <HelenHook/Log.h>
#include <windows.h>
#include <stdexcept>

namespace helen {
StagedFileCopy::StagedFileCopy(const std::filesystem::path& source) {
    wchar_t temporary[MAX_PATH];
    if (!GetTempFileNameW(source.parent_path().c_str(), L"hgi", 0, temporary)) {
        throw std::runtime_error("Private INI staging allocation failed");
    }
    Path = temporary;
    if (!CopyNative(source, Path)) {
        const DWORD error = GetLastError();
        if (!RemoveNative(Path)) { Logf(L"[files] Failed initialization cleanup path=%ls error=%lu", Path.c_str(), GetLastError()); }
        throw std::runtime_error("Private INI staging copy failed: " + std::to_string(error));
    }
}
StagedFileCopy::~StagedFileCopy() noexcept {
    if (!Closed && !RetainedForRecovery && !RemoveNative(Path)) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND) { Logf(L"[files] Unwind staging cleanup failed path=%ls error=%lu", Path.c_str(), error); }
    }
}
const std::filesystem::path& StagedFileCopy::GetPath() const noexcept { return Path; }
void StagedFileCopy::Close() {
    if (RetainedForRecovery) { throw std::logic_error("Recovery artifact requires explicit external recovery"); }
    if (Closed) { return; }
    if (!RemoveNative(Path) && GetLastError() != ERROR_FILE_NOT_FOUND) {
        throw std::runtime_error("Private INI staging cleanup failed: " + std::to_string(GetLastError()));
    }
    Closed = true;
}
void StagedFileCopy::PreserveForRecovery() noexcept { RetainedForRecovery = true; }
bool StagedFileCopy::CopyNative(const std::filesystem::path& source, const std::filesystem::path& destination) {
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    const auto copy = kernel ? reinterpret_cast<decltype(&CopyFileW)>(GetProcAddress(kernel, "CopyFileW")) : nullptr;
    if (!copy) { SetLastError(ERROR_PROC_NOT_FOUND); return false; }
    return copy(source.c_str(), destination.c_str(), FALSE) != FALSE;
}
bool StagedFileCopy::RemoveNative(const std::filesystem::path& path) noexcept {
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    const auto remove = kernel ? reinterpret_cast<decltype(&DeleteFileW)>(GetProcAddress(kernel, "DeleteFileW")) : nullptr;
    if (!remove) { SetLastError(ERROR_PROC_NOT_FOUND); return false; }
    return remove(path.c_str()) != FALSE;
}
}
