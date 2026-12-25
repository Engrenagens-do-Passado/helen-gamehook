#include <HelenHook/SharedHookAdmission.h>
#include <windows.h>
#include <stdexcept>
#include <utility>

namespace helen {
std::shared_ptr<const std::vector<std::uint8_t>> SharedHookAdmission::ReadSnapshot(const PackScopedHookDefinition& hook) {
    const std::optional<std::filesystem::path> path = hook.AssetResolver.Resolve(hook.Definition.Blob.AssetPath);
    if (!path) { throw std::invalid_argument("Shared hook asset could not be resolved inside its pack"); }
    const HANDLE raw = CreateFileW(path->c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (raw == INVALID_HANDLE_VALUE) { throw std::runtime_error("Shared hook asset could not be pinned for reading"); }
    const std::unique_ptr<void, decltype(&CloseHandle)> file(raw, CloseHandle);
    BY_HANDLE_FILE_INFORMATION information{};
    LARGE_INTEGER length{};
    if (!GetFileInformationByHandle(file.get(), &information) ||
        (information.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0 ||
        !GetFileSizeEx(file.get(), &length) || length.QuadPart < 1 || length.QuadPart > 1048576) {
        throw std::invalid_argument("Shared hook requires an ordinary blob of 1..1048576 bytes");
    }
    auto bytes = std::make_shared<std::vector<std::uint8_t>>(static_cast<std::size_t>(length.QuadPart));
    DWORD read = 0;
    if (!ReadFile(file.get(), bytes->data(), static_cast<DWORD>(bytes->size()), &read, nullptr) || read != bytes->size()) {
        throw std::runtime_error("Shared hook asset snapshot could not be read completely");
    }
    return bytes;
}

bool SharedHookAdmission::Equivalent(const PackScopedHookDefinition& left, const PackScopedHookDefinition& right) {
    const HookDefinition& first = left.Definition;
    const HookDefinition& second = right.Definition;
    if (!first.Shared || !second.Shared || !left.SharedBlob || !right.SharedBlob ||
        first.Id != second.Id || first.RequiredLiveInterface != second.RequiredLiveInterface ||
        first.ModuleName != second.ModuleName || first.SectionName != second.SectionName ||
        first.RelativeVirtualAddress != second.RelativeVirtualAddress || first.Pattern != second.Pattern ||
        first.ExpectedBytes != second.ExpectedBytes || first.Action != second.Action ||
        first.OverwriteLength != second.OverwriteLength || first.ResumeOffsetFromTarget != second.ResumeOffsetFromTarget ||
        first.Blob.EntryOffset != second.Blob.EntryOffset || first.Blob.Relocations.size() != second.Blob.Relocations.size() ||
        *left.SharedBlob != *right.SharedBlob) { return false; }
    for (std::size_t index = 0; index < first.Blob.Relocations.size(); ++index) {
        const HookBlobRelocationDefinition& a = first.Blob.Relocations[index];
        const HookBlobRelocationDefinition& b = second.Blob.Relocations[index];
        if (a.Offset != b.Offset || a.Encoding != b.Encoding || a.Source.Kind != b.Source.Kind || a.Source.Slot != b.Source.Slot ||
            a.Source.ModuleName != b.Source.ModuleName || a.Source.ExportName != b.Source.ExportName || a.Source.BlobOffset != b.Source.BlobOffset) { return false; }
    }
    return true;
}

bool SharedHookAdmission::TryAppend(std::vector<PackScopedHookDefinition>& hooks, PackScopedHookDefinition candidate, std::string& failure) {
    try {
        if (candidate.Definition.Shared) { candidate.SharedBlob = ReadSnapshot(candidate); }
        for (const PackScopedHookDefinition& previous : hooks) {
            if (previous.Definition.Id != candidate.Definition.Id) { continue; }
            if (!Equivalent(previous, candidate)) {
                failure = "Conflicting hook id '" + candidate.Definition.Id + "' declared by packs '" + previous.PackId + "' and '" + candidate.PackId + "'.";
                return false;
            }
            failure.clear();
            return true;
        }
        hooks.push_back(std::move(candidate));
        failure.clear();
        return true;
    } catch (const std::exception& error) {
        failure = "Shared hook admission failed: " + std::string(error.what());
        return false;
    }
}
}
