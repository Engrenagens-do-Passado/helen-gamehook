#include "X86SessionPayloadApply.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86SessionPayloadApply::X86SessionPayloadApply(const X86SessionConfig& session,const X86ConfigCacheReader& cache,
    const MainImagePayloadBinding& payload,const X86PayloadApplication& application,const X86OwnerInt32Binding& scalar,
    const X86RenderingFlush& rendering,const LiveIniGrant& grant,std::uint32_t scalarField,std::uint32_t payloadMask,
    std::vector<ConfigPayloadField> beforeGuards,std::vector<ConfigPayloadField> reloadGuards)
    : Session(session),Cache(cache),Payload(payload),Application(application),Scalar(scalar),Rendering(rendering),Grant(grant),
      ScalarField(scalarField),PayloadMask(payloadMask),BeforeGuards(std::move(beforeGuards)),ReloadGuards(std::move(reloadGuards)) {
    if (ScalarField>=Grant.Fields.size() || PayloadMask==0 || (PayloadMask & ~Grant.AllowedMask)!=0 ||
        BeforeGuards.empty() || BeforeGuards.size()>31 || ReloadGuards.empty() || ReloadGuards.size()>31) {
        throw std::invalid_argument("Session payload application has invalid native field roles");
    }
    for (std::uint32_t index=0; index<31; ++index) {
        if ((PayloadMask & (std::uint32_t{1} << index))!=0 && !Payload.Layout.RequireField(index).Writable) {
            throw std::invalid_argument("Session payload projection selects a readonly field");
        }
    }
    RequireGuards(BeforeGuards);
    RequireGuards(ReloadGuards);
}
void X86SessionPayloadApply::RequireGuards(std::span<const ConfigPayloadField> guards) const {
    for (std::size_t index=0; index<guards.size(); ++index) {
        const auto& field=guards[index];
        (void)Payload.Layout.RequireField(field.PayloadField);
        for (std::size_t previous=0; previous<index; ++previous) {
            const auto& other=guards[previous];
            if (field.PayloadField==other.PayloadField ||
                (_wcsicmp(field.Config.Section.c_str(),other.Config.Section.c_str())==0 &&
                 _wcsicmp(field.Config.Key.c_str(),other.Config.Key.c_str())==0)) {
                throw std::invalid_argument("Session payload guards repeat a field or cache key");
            }
        }
    }
}
void X86SessionPayloadApply::RequireReady(const SessionConfigSnapshot& session,std::span<const std::byte> baseline,
    std::span<const std::byte> incoming,const OwnerInt32Snapshot& scalar,std::span<const double> values,std::uint32_t selectedMask) const {
    if (values.size()!=Grant.Fields.size() || (selectedMask & ~Grant.AllowedMask)!=0) {
        throw std::invalid_argument("Session payload target exceeds native field authority");
    }
    for (std::size_t index=0; index<values.size(); ++index) { (void)Grant.Fields[index].Encode(values[index]); }
    const auto expected=Payload.Layout.BuildSelected(baseline,values,selectedMask & PayloadMask);
    if (!std::equal(expected.begin(),expected.end(),incoming.begin(),incoming.end())) {
        throw std::invalid_argument("Incoming settings payload differs from the complete approved selected copy");
    }
    Session.Require(session);
    Cache.RequireIdentity(session.Cache);
    Application.RequireReady(baseline,incoming);
    Cache.RequirePayload(BeforeGuards,Payload.Layout,baseline,session.Filename);
    if (values[ScalarField]!=scalar.Value) {
        if ((selectedMask & (std::uint32_t{1} << ScalarField))==0) { throw std::invalid_argument("Scalar target differs without a selected field"); }
        Scalar.RequireReady(scalar,values[ScalarField]);
    } else {
        Scalar.Verify(scalar,scalar.Value);
    }
    Cache.RequireIdentity(session.Cache);
}
void X86SessionPayloadApply::Apply(const SessionConfigSnapshot& session,std::span<const std::byte> baseline,
    std::span<const std::byte> incoming,const OwnerInt32Snapshot& scalar,std::span<const double> values,std::uint32_t selectedMask) const {
    RequireReady(session,baseline,incoming,scalar,values,selectedMask);
    Session.Reload(session);
    Session.VerifySelected(session,Grant.Fields,values,selectedMask);
    Cache.RequirePayload(ReloadGuards,Payload.Layout,incoming,session.Filename);
    Cache.RequireIdentity(session.Cache);
    if (values[ScalarField]!=scalar.Value) { Scalar.Apply(scalar,values[ScalarField]); }
    Application.Apply(baseline,incoming);
    Rendering.Flush();
    Verify(session,incoming,scalar,values,selectedMask);
}
void X86SessionPayloadApply::Verify(const SessionConfigSnapshot& session,std::span<const std::byte> incoming,
    const OwnerInt32Snapshot& scalar,std::span<const double> values,std::uint32_t selectedMask) const {
    if (values.size()!=Grant.Fields.size() || (selectedMask & ~Grant.AllowedMask)!=0) { throw std::invalid_argument("Settings readback exceeds field authority"); }
    Application.Verify(incoming,values,selectedMask & PayloadMask);
    Scalar.Verify(scalar,values[ScalarField]);
    Session.VerifySelected(session,Grant.Fields,values,selectedMask);
    Cache.RequirePayload(ReloadGuards,Payload.Layout,incoming,session.Filename);
    Session.Require(session);
}
}
