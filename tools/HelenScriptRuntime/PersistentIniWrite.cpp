#include "PersistentIniWrite.h"
#include "PersistentIniWriter.h"
#include "ScriptAssetReader.h"
#include "NativeFileHandle.h"
#include <HelenHook/IniTextCodec.h>
#include <array>
#include <stdexcept>
#include <system_error>

namespace helen::script {
PersistentIniWrite::PersistentIniWrite(PersistentIniWriter& owner) : Owner(owner) {}
PersistentIniWrite::~PersistentIniWrite() noexcept {
    if (!Completed && MutationStarted) {
        Owner.Locked = true;
        Backup->PreserveForRecovery();
    } else if (!MutationStarted) {
        if (Route) { Route->CancelWithoutWrite(); }
        if (Record) {
            try { Record->Remove(); }
            catch (...) { Owner.Locked = true; Backup->PreserveForRecovery(); }
        }
        if (!Owner.Locked) { Owner.Recovery.reset(); }
    }
    Owner.Busy = false;
}
void PersistentIniWrite::Complete() {
    if (Completed || Owner.Locked || !Committed.has_value()) { throw std::logic_error("Persistent transaction cannot be completed in its current state"); }
    try {
        Owner.Setting.RequireCurrent(*Committed);
        Record->MarkCommitted();
        Backup->Close();
        Record->Remove();
    } catch (...) {
        Owner.Locked = true;
        Backup->PreserveForRecovery();
        throw;
    }
    Owner.Recovery.reset();
    Completed = true;
}
void PersistentIniWrite::Apply(const PersistentIniSnapshot& snapshot, const std::string& value) {
    const IniValueEdit edit(std::wstring(Owner.Setting.Section.begin(), Owner.Setting.Section.end()),
        std::wstring(Owner.Setting.Key.begin(), Owner.Setting.Key.end()), std::wstring(value.begin(), value.end()));
    Owner.Setting.RequireCurrent(snapshot);
    for (const auto& path : Owner.Setting.Paths) { PersistentRecoveryRecord::RequireAbsent(path); }
    auto document = IniTextCodec::Decode(snapshot.Bytes);
    if (!document || !IniTextCodec::UpsertValue(document->Lines, Owner.Setting.Section, Owner.Setting.Key, value)) {
        throw std::invalid_argument("Persistent proposal could not be encoded");
    }
    const auto proposed = IniTextCodec::Encode(*document);
    if (!proposed || proposed->size() > 16 * 1024 * 1024) { throw std::invalid_argument("Persistent proposal exceeds its encoding or byte budget"); }
    DWORD error = ERROR_SUCCESS;
    Route = Owner.Routing.BeginTrustedWrite({snapshot.Path}, error);
    if (!Route) { throw std::system_error(error, std::system_category(), "Acquire persistent route transaction"); }
    Owner.Setting.RequireCurrent(snapshot);
    Backup = std::make_unique<StagedFileCopy>(snapshot.Path);
    if (ScriptAssetReader::ReadConfiguration(Backup->GetPath()) != snapshot.Bytes) { throw std::runtime_error("Persistent backup does not match captured original"); }
    Owner.Recovery = Backup->GetPath();
    Record = PersistentRecoveryRecord::Create(snapshot.Path, Backup->GetPath(), snapshot.Bytes, *proposed);
    WriteOriginal(snapshot, *proposed);
    if (!Route->SynchronizeIniEdits(std::array<IniValueEdit, 1>{edit}, error)) {
        throw std::system_error(error, std::system_category(), "Synchronize persistent key to session");
    }
    Route.reset();
    const auto verified = Owner.Setting.Capture();
    if (verified.Path != snapshot.Path || verified.Bytes != *proposed || verified.Value != value) {
        throw std::runtime_error("Persistent write failed final selection/content verification");
    }
    Committed.emplace(verified);
}
std::string PersistentIniWrite::ReadHandle(HANDLE file) {
    const NativeFileApi& native = NativeFileApi::Get();
    LARGE_INTEGER size{};
    LARGE_INTEGER start{};
    if (!native.Size(file, &size) || size.QuadPart < 0 || size.QuadPart > 16 * 1024 * 1024 ||
        !native.Seek(file, start, nullptr, FILE_BEGIN)) { throw std::runtime_error("Persistent handle read exceeds its bounds or cannot seek"); }
    std::string bytes(static_cast<std::size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    if (!native.Read(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) || read != bytes.size()) {
        throw std::runtime_error("Persistent handle read was incomplete");
    }
    return bytes;
}
void PersistentIniWrite::WriteOriginal(const PersistentIniSnapshot& snapshot, const std::string& proposed) {
    const NativeFileApi& native = NativeFileApi::Get();
    NativeFileHandle file(native.Open(snapshot.Path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT, nullptr), native);
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.Get() == INVALID_HANDLE_VALUE || !native.Info(file.Get(), &info)) {
        throw std::system_error(GetLastError(), std::system_category(), "Pin original for persistent write");
    }
    const std::uint64_t index = (static_cast<std::uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow;
    if (info.nNumberOfLinks != 1 || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        info.dwVolumeSerialNumber != snapshot.VolumeSerial || index != snapshot.FileIndex || ReadHandle(file.Get()) != snapshot.Bytes) {
        throw std::runtime_error("Persistent original changed before exclusive write");
    }
    LARGE_INTEGER start{};
    if (!native.Seek(file.Get(), start, nullptr, FILE_BEGIN)) { throw std::runtime_error("Cannot seek persistent original for write"); }
    MutationStarted = true;
    DWORD written = 0;
    if (!native.Write(file.Get(), proposed.data(), static_cast<DWORD>(proposed.size()), &written, nullptr) || written != proposed.size() ||
        !native.Truncate(file.Get()) || !native.Flush(file.Get()) || ReadHandle(file.Get()) != proposed) {
        throw std::runtime_error("Persistent original mutation failed verification; recovery required");
    }
    if (!native.Close(file.Release())) { throw std::runtime_error("Persistent original close failed; recovery required"); }
}
}
