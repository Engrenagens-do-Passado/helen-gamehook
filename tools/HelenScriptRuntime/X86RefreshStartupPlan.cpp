#include "X86RefreshStartupPlan.h"
#include "X86RefreshStartupHook.h"
#include <stdexcept>

namespace helen::script {
X86RefreshStartupPlan::X86RefreshStartupPlan(const BuildMatchDefinition& match,const X86RefreshDefinition& definition)
    : Match(match),Definition(definition) {
    if (Match.ExecutableName.empty() || Match.FileSize==0 || Match.Sha256.size()!=64 ||
        Match.Sha256.find_first_not_of("0123456789abcdef")!=std::string::npos) {
        throw std::invalid_argument("Refresh startup plan requires an exact executable match");
    }
}
void X86RefreshStartupPlan::Install() const { X86RefreshStartupHook::Install(Definition,Match); }
}
