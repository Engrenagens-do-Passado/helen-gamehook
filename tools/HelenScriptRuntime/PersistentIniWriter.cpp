#include "PersistentIniWriter.h"
#include "PersistentIniWrite.h"
#include <stdexcept>

namespace helen::script {
PersistentIniWriter::PersistentIniWriter(PersistentIniSetting& setting, FileWriteRoutingService& routing)
    : Setting(setting), Routing(routing) {}
std::unique_ptr<PersistentIniWrite> PersistentIniWriter::Begin(const PersistentIniSnapshot& snapshot, const std::string& value) {
    if (Locked || Busy) { throw std::logic_error("Persistent writer is locked or already awaiting completion"); }
    auto operation = std::unique_ptr<PersistentIniWrite>(new PersistentIniWrite(*this));
    Busy = true;
    operation->Apply(snapshot, value);
    return operation;
}
bool PersistentIniWriter::IsLocked() const noexcept { return Locked; }
const std::optional<std::filesystem::path>& PersistentIniWriter::RecoveryPath() const noexcept { return Recovery; }
}
