#include <HelenHook/FileWriteRoutingTransaction.h>

#include <HelenHook/FileWriteRoutingService.h>

namespace helen {
FileWriteRoutingTransaction::FileWriteRoutingTransaction(FileWriteRoutingService &service, std::vector<std::wstring> route_keys,
                                                         std::unique_lock<std::mutex> &&lock)
    : service_(&service), route_keys_(std::move(route_keys)), lock_(std::move(lock)) {
}

FileWriteRoutingTransaction::~FileWriteRoutingTransaction() {
    if (!settled_) {
        service_->LatchRoutesFailed(route_keys_);
        settled_ = true;
    }

    if (lock_.owns_lock()) {
        lock_.unlock();
    }
}

bool FileWriteRoutingTransaction::Synchronize(DWORD &error) {
    if (settled_) {
        error = ERROR_INVALID_STATE;
        return false;
    }

    const bool result = service_->SynchronizeRoutes(route_keys_, error);
    settled_ = true;
    if (lock_.owns_lock()) {
        lock_.unlock();
    }

    return result;
}

void FileWriteRoutingTransaction::CancelWithoutWrite() {
    if (settled_) {
        return;
    }

    settled_ = true;
    if (lock_.owns_lock()) {
        lock_.unlock();
    }
}

bool FileWriteRoutingTransaction::SynchronizeIniEdits(std::span<const IniValueEdit> edits, DWORD& error) {
    if (settled_) { error = ERROR_INVALID_STATE; return false; }
    bool valid = !edits.empty() && edits.size() <= 64;
    for (std::size_t index = 0; valid && index < edits.size(); ++index) {
        for (std::size_t earlier = 0; earlier < index; ++earlier) {
            if (_wcsicmp(edits[index].Section.c_str(), edits[earlier].Section.c_str()) == 0 &&
                _wcsicmp(edits[index].Key.c_str(), edits[earlier].Key.c_str()) == 0) { valid = false; break; }
        }
    }
    bool result = false;
    if (valid) { result = service_->SynchronizeRoutes(route_keys_, error, edits); }
    else { error = ERROR_INVALID_PARAMETER; service_->LatchRoutesFailed(route_keys_); }
    settled_ = true;
    if (lock_.owns_lock()) { lock_.unlock(); }
    return result;
}
} // namespace helen
