#include "PinnedWorkerImage.h"
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

namespace helen::script {
PinnedWorkerImage::PinnedWorkerImage(const std::filesystem::path& path, std::string_view approvedSha256)
    : Path(path), Directories(PinDirectories(path)), File(OpenApprovedImage(path, approvedSha256)) {}

const std::filesystem::path& PinnedWorkerImage::GetPath() const noexcept { return Path; }

std::vector<sandbox::NativeHandle> PinnedWorkerImage::PinDirectories(const std::filesystem::path& path) {
    if (!path.is_absolute() || path != path.lexically_normal() || path.root_name().wstring().size() != 2) {
        throw std::invalid_argument("Approved worker requires an absolute normalized local drive path");
    }
    std::vector<sandbox::NativeHandle> handles;
    std::filesystem::path current = path.root_path();
    std::vector<std::filesystem::path> ancestors{current};
    for (const auto& component : path.parent_path().relative_path()) {
        current /= component;
        ancestors.push_back(current);
    }
    for (const auto& directory : ancestors) {
        sandbox::NativeHandle handle(CreateFileW(directory.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
        BY_HANDLE_FILE_INFORMATION info{};
        if (handle.Get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(handle.Get(), &info)) {
            throw std::system_error(GetLastError(), std::system_category(), "Pin approved worker ancestor");
        }
        if ((info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 || (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            throw std::invalid_argument("Approved worker ancestor must be an ordinary directory");
        }
        handles.push_back(std::move(handle));
    }
    return handles;
}

sandbox::NativeHandle PinnedWorkerImage::OpenApprovedImage(const std::filesystem::path& path, std::string_view approvedSha256) {
    sandbox::NativeHandle file(CreateFileW(path.c_str(), FILE_READ_DATA | FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.Get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.Get(), &info)) {
        throw std::system_error(GetLastError(), std::system_category(), "Open approved worker image");
    }
    if ((info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) != 0 || info.nNumberOfLinks != 1) {
        throw std::invalid_argument("Approved worker must be an ordinary single-link file");
    }
    VerifyHash(file.Get(), approvedSha256);
    return file;
}

void PinnedWorkerImage::VerifyHash(HANDLE file, std::string_view approvedSha256) {
    if (approvedSha256.size() != 64 || approvedSha256.find_first_not_of("0123456789ABCDEF") != std::string_view::npos) {
        throw std::invalid_argument("Worker approval requires an uppercase SHA-256 digest");
    }
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size)) { throw std::system_error(GetLastError(), std::system_category(), "Approved worker size"); }
    if (size.QuadPart <= 0 || size.QuadPart > 64 * 1024 * 1024) { throw std::invalid_argument("Approved worker image exceeds its size budget"); }
    BCRYPT_HASH_HANDLE raw = nullptr;
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &raw, nullptr, 0, nullptr, 0, 0) != 0) {
        throw std::runtime_error("Worker SHA-256 allocation failed");
    }
    std::unique_ptr<void, decltype(&BCryptDestroyHash)> hash(raw, BCryptDestroyHash);
    std::array<unsigned char, 65536> buffer{};
    std::int64_t total = 0;
    while (total < size.QuadPart) {
        DWORD received = 0;
        if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &received, nullptr)) {
            throw std::system_error(GetLastError(), std::system_category(), "Read pinned worker image");
        }
        if (received == 0 || received > size.QuadPart - total) { throw std::runtime_error("Pinned worker image changed size during verification"); }
        if (BCryptHashData(hash.get(), buffer.data(), received, 0) != 0) { throw std::runtime_error("Worker SHA-256 update failed"); }
        total += received;
    }
    std::array<unsigned char, 32> digest{};
    if (BCryptFinishHash(hash.get(), digest.data(), static_cast<ULONG>(digest.size()), 0) != 0) { throw std::runtime_error("Worker SHA-256 finalization failed"); }
    std::string actual;
    actual.reserve(64);
    for (unsigned char value : digest) {
        actual.push_back("0123456789ABCDEF"[value >> 4]);
        actual.push_back("0123456789ABCDEF"[value & 15]);
    }
    if (actual != approvedSha256) { throw std::invalid_argument("Worker image does not match its approved SHA-256"); }
}
}
