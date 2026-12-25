#include "FullStateIniProposal.h"
#include "NumericStateCodec.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace helen::script {
FullStateIniProposal::FullStateIniProposal(const LiveIniGrant& grant) : Grant(grant) {}
std::vector<helen::IniValueEdit> FullStateIniProposal::BuildFromRequest(const NumericStateCodec& codec,
    std::span<const double> captured,std::span<const double> request,std::span<const double> proposal,std::uint32_t derivedTriggers) const {
    if (Grant.Fields.size()<2 || captured.size()!=Grant.Fields.size()) {
        throw std::invalid_argument("Menu request requires complete direct and auxiliary native state");
    }
    const std::size_t count = Grant.Fields.size()-1;
    const std::uint32_t directMask = (std::uint32_t{1} << count)-1;
    if ((derivedTriggers & ~directMask)!=0 || (derivedTriggers & ~Grant.AllowedMask)!=0) {
        throw std::invalid_argument("Derived triggers exceed approved direct fields");
    }
    if (request.size()!=2*count+2 || !std::isfinite(request[0]) || std::trunc(request[0])!=request[0] ||
        request[0]<0 || request[0]>static_cast<double>(directMask)) {
        throw std::invalid_argument("Menu request has an invalid shape or direct-field mask");
    }
    const auto requestedMask = static_cast<std::uint32_t>(request[0]);
    if ((requestedMask & ~Grant.AllowedMask)!=0) { throw std::invalid_argument("Menu request exceeds native field authority"); }
    if (request.back()!=captured.back()) { throw std::runtime_error("Requested auxiliary baseline differs from captured native state"); }
    auto edits = BuildFromMenuBaseline(codec,captured,request.subspan(1,count),proposal);
    const auto draft = codec.Encode(request.subspan(1+count,count));
    if (!std::equal(draft.begin(),draft.end(),proposal.begin()+1,proposal.end()-1)) {
        throw std::invalid_argument("Worker proposal differs from the encoded requested draft");
    }
    const auto changed = static_cast<std::uint32_t>(proposal[0]);
    if ((changed & directMask & ~requestedMask)!=0) { throw std::invalid_argument("Worker proposal changes a field excluded by the request"); }
    if ((changed & ~directMask)!=0 && (changed & derivedTriggers)==0) {
        throw std::invalid_argument("Auxiliary proposal has no approved direct-field trigger");
    }
    return edits;
}
std::vector<helen::IniValueEdit> FullStateIniProposal::BuildFromMenuBaseline(const NumericStateCodec& codec,
    std::span<const double> captured, std::span<const double> menu, std::span<const double> proposal) const {
    if (captured.size() != Grant.Fields.size() || menu.size() > captured.size()) {
        throw std::invalid_argument("Captured state must contain every approved field and its menu prefix");
    }
    auto baseline = codec.RequireBaseline(captured.first(menu.size()),menu);
    const auto trailing = captured.subspan(menu.size());
    baseline.insert(baseline.end(),trailing.begin(),trailing.end());
    return Build(baseline,proposal);
}
std::vector<helen::IniValueEdit> FullStateIniProposal::Build(std::span<const double> baseline, std::span<const double> proposal) const {
    if (baseline.size() != Grant.Fields.size() || proposal.size() != Grant.Fields.size() + 1) {
        throw std::invalid_argument("Full-state INI proposal must contain every declared field");
    }
    if (!std::isfinite(proposal[0]) || std::trunc(proposal[0]) != proposal[0] || proposal[0] < 0 || proposal[0] > 2147483647.0) {
        throw std::invalid_argument("Full-state INI change mask is not a bounded integer");
    }
    const auto requested = static_cast<std::uint32_t>(proposal[0]);
    if ((requested & ~Grant.AllowedMask) != 0) { throw std::invalid_argument("Full-state INI change mask exceeds native authority"); }
    std::uint32_t actual = 0;
    std::vector<helen::IniValueEdit> edits;
    edits.reserve(Grant.Fields.size());
    for (std::size_t index = 0; index < Grant.Fields.size(); ++index) {
        (void)Grant.Fields[index].Encode(baseline[index]);
        const helen::IniValueEdit edit = Grant.Fields[index].Encode(proposal[index + 1]);
        if (baseline[index] != proposal[index + 1]) {
            actual |= std::uint32_t{1} << index;
            edits.push_back(edit);
        }
    }
    if (actual != requested) { throw std::invalid_argument("Full-state INI change mask differs from the actual state transition"); }
    return edits;
}
}
