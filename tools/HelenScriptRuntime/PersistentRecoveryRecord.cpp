#include "PersistentRecoveryRecord.h"
#include <bcrypt.h>
#include <array>
#include <stdexcept>
#include <system_error>

#pragma comment(lib, "bcrypt.lib")

namespace helen::script {
PersistentRecoveryRecord::PersistentRecoveryRecord(std::string evidence, NativeFileHandle file)
    : Evidence(std::move(evidence)), File(std::move(file)) {}
std::filesystem::path PersistentRecoveryRecord::PathForOriginal(const std::filesystem::path& original) {
    return std::filesystem::path(original.native() + L".helenhook-recovery.json");
}
void PersistentRecoveryRecord::RequireAbsent(const std::filesystem::path& original) {
    const auto path = PathForOriginal(original);
    if (NativeFileApi::Get().Attributes(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        throw std::runtime_error("Persistent original has unresolved recovery evidence; explicit recovery required");
    }
    const DWORD error = GetLastError();
    if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND) {
        throw std::system_error(error, std::system_category(), "Inspect persistent recovery marker");
    }
}
std::string PersistentRecoveryRecord::EncodePath(const std::filesystem::path& path) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string encoded = "\"";
    for (const wchar_t unit : path.native()) {
        const unsigned value = static_cast<unsigned short>(unit);
        encoded += "\\u";
        for (int shift = 12; shift >= 0; shift -= 4) { encoded += digits[(value >> shift) & 15]; }
    }
    return encoded + "\"";
}
std::string PersistentRecoveryRecord::Hash(const std::string& bytes) {
    if (bytes.size() > 16 * 1024 * 1024) { throw std::invalid_argument("Recovery hash exceeds its byte budget"); }
    std::array<UCHAR, 32> digest{};
    // BCrypt's input parameter is not const-qualified, but hashing does not modify the input bytes.
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
        reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())), static_cast<ULONG>(bytes.size()), digest.data(),
        static_cast<ULONG>(digest.size())) != 0) { throw std::runtime_error("Recovery SHA-256 failed"); }
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string result;
    result.reserve(64);
    for (const UCHAR value : digest) { result += digits[value >> 4]; result += digits[value & 15]; }
    return result;
}
void PersistentRecoveryRecord::VerifyBackup(const std::filesystem::path& backup, const std::string& baseline) {
    const auto& native = NativeFileApi::Get();
    NativeFileHandle file(native.Open(backup.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT, nullptr), native);
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.Get() == INVALID_HANDLE_VALUE || !native.Info(file.Get(), &info) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        info.nFileSizeHigh != 0 || info.nFileSizeLow != baseline.size()) { throw std::runtime_error("Recovery backup identity/size verification failed"); }
    std::string captured(baseline.size(), '\0');
    DWORD read = 0;
    if (!native.Read(file.Get(), captured.data(), static_cast<DWORD>(captured.size()), &read, nullptr) || read != captured.size() ||
        captured != baseline || !native.Flush(file.Get())) { throw std::runtime_error("Recovery backup byte verification/flush failed"); }
    if (!native.Close(file.Release())) { throw std::runtime_error("Recovery backup checked close failed"); }
}
std::unique_ptr<PersistentRecoveryRecord> PersistentRecoveryRecord::Create(const std::filesystem::path& original,
    const std::filesystem::path& backup, const std::string& baseline, const std::string& proposed) {
    RequireAbsent(original);
    VerifyBackup(backup, baseline);
    std::string evidence = ",\"original\":" + EncodePath(original) + ",\"backup\":" + EncodePath(backup) +
        ",\"baselineSha256\":\"" + Hash(baseline) + "\",\"proposedSha256\":\"" + Hash(proposed) + "\"}";
    const auto path = PathForOriginal(original);
    const auto& native = NativeFileApi::Get();
    NativeFileHandle file(native.Open(path.c_str(), GENERIC_READ | GENERIC_WRITE | DELETE, FILE_SHARE_READ, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr), native);
    if (file.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(), std::system_category(), "Create persistent recovery record"); }
    auto record = std::unique_ptr<PersistentRecoveryRecord>(new PersistentRecoveryRecord(std::move(evidence), std::move(file)));
    try { record->WritePhase("prepared"); }
    catch (...) { record->Remove(); throw; }
    return record;
}
void PersistentRecoveryRecord::WritePhase(const char* phase) {
    const std::string bytes = std::string("{\"schemaVersion\":1,\"phase\":\"") + phase + "\"" + Evidence;
    if (bytes.size() > 65536) { throw std::length_error("Recovery record exceeds its fixed byte budget"); }
    const auto& native = NativeFileApi::Get();
    LARGE_INTEGER start{};
    DWORD written = 0;
    if (!native.Seek(File.Get(), start, nullptr, FILE_BEGIN) ||
        !native.Write(File.Get(), bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) || written != bytes.size() ||
        !native.Truncate(File.Get()) || !native.Flush(File.Get()) || !native.Seek(File.Get(), start, nullptr, FILE_BEGIN)) {
        throw std::runtime_error("Recovery record write/flush failed");
    }
    std::string verified(bytes.size(), '\0');
    DWORD read = 0;
    if (!native.Read(File.Get(), verified.data(), static_cast<DWORD>(verified.size()), &read, nullptr) || read != verified.size() || verified != bytes) {
        throw std::runtime_error("Recovery record readback failed");
    }
}
void PersistentRecoveryRecord::MarkCommitted() { WritePhase("committed"); }
void PersistentRecoveryRecord::Remove() {
    FILE_DISPOSITION_INFO disposition{};
    disposition.DeleteFile = TRUE;
    const auto& native = NativeFileApi::Get();
    if (!native.SetInformation(File.Get(), FileDispositionInfo, &disposition, sizeof(disposition))) {
        throw std::runtime_error("Owned recovery record deletion failed");
    }
    if (!native.Close(File.Release())) { throw std::runtime_error("Owned recovery record close failed"); }
}
}
