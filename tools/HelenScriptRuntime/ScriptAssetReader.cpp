#include "ScriptAssetReader.h"
#include "NativeFileHandle.h"
#include <stdexcept>
#include <system_error>
#include <vector>

namespace helen::script {
std::string ScriptAssetReader::Read(const std::filesystem::path& path, unsigned long maximum) {
    if (maximum == 0 || maximum > 65536) { throw std::invalid_argument("Script asset exceeds its byte budget"); }
    return ReadBounded(path, maximum, false).Bytes;
}
std::string ScriptAssetReader::ReadConfiguration(const std::filesystem::path& path) { return ReadConfigurationSnapshot(path).Bytes; }
FileContentSnapshot ScriptAssetReader::ReadConfigurationSnapshot(const std::filesystem::path& path) { return ReadBounded(path, 16UL * 1024 * 1024, true); }
FileContentSnapshot ScriptAssetReader::ReadBounded(const std::filesystem::path& path, unsigned long maximum, bool allowEmpty) {
    if (!path.is_absolute() || path != path.lexically_normal() ||
        path.root_name().wstring().size() != 2 || path.native().find(L':', 2) != std::wstring::npos) {
        throw std::invalid_argument("Script asset requires a normalized local path and bounded byte budget");
    }
    const NativeFileApi& native = NativeFileApi::Get();
    std::vector<NativeFileHandle> ancestors;
    std::filesystem::path current = path.root_path();
    std::vector<std::filesystem::path> directories{current};
    for (const std::filesystem::path& part : path.parent_path().relative_path()) {
        current /= part;
        directories.push_back(current);
    }
    for (const std::filesystem::path& directory : directories) {
        NativeFileHandle handle(native.Open(directory.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr), native);
        BY_HANDLE_FILE_INFORMATION info{};
        if (handle.Get() == INVALID_HANDLE_VALUE || !native.Info(handle.Get(), &info)) {
            throw std::system_error(GetLastError(), std::system_category(), "Pin script asset ancestor");
        }
        if ((info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            throw std::invalid_argument("Script asset ancestor is not an ordinary directory");
        }
        ancestors.push_back(std::move(handle));
    }
    NativeFileHandle file(native.Open(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr), native);
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.Get() == INVALID_HANDLE_VALUE || !native.Info(file.Get(), &info)) {
        throw std::system_error(GetLastError(), std::system_category(), "Open script asset");
    }
    if ((info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        info.nNumberOfLinks != 1 || info.nFileSizeHigh != 0 || (!allowEmpty && info.nFileSizeLow == 0) || info.nFileSizeLow > maximum) {
        throw std::invalid_argument("Script asset must be a bounded ordinary single-link file");
    }
    std::string content(info.nFileSizeLow, '\0');
    DWORD read = 0;
    if (!native.Read(file.Get(), content.data(), info.nFileSizeLow, &read, nullptr) || read != info.nFileSizeLow) {
        throw std::runtime_error("Script asset read was incomplete");
    }
    const std::uint64_t fileIndex = (static_cast<std::uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
    return FileContentSnapshot(std::move(content), info.dwVolumeSerialNumber, fileIndex);
}
}
