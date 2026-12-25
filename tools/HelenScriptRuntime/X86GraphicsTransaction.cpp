#include "X86GraphicsTransaction.h"
#include <stdexcept>

namespace helen::script {
X86GraphicsTransaction::X86GraphicsTransaction(const X86GraphicsCapture& capture,const X86SessionConfig& session,
    const X86SessionPayloadApply& settings,const X86DisplayApplication& display,const X86RenderingFlush& rendering,
    const MainImagePayloadBinding& payload,const NumericStateCodec& codec,const GraphicsTransactionPolicy& policy)
    : Owner(std::this_thread::get_id()),Capture(capture),Session(session),Settings(settings),Display(display),Rendering(rendering),
      Payload(payload),Codec(codec),Policy(policy),Validator(policy.Grant) {}
void X86GraphicsTransaction::RequirePhase(Step phase) const {
    if (std::this_thread::get_id()!=Owner) { throw std::logic_error("Graphics transaction requires its native owner thread"); }
    if (Phase!=phase) { throw std::logic_error("Graphics transaction phase is not eligible"); }
}
std::vector<double> X86GraphicsTransaction::ReadState() const {
    RequirePhase(Step::Idle);
    const std::wstring filename=Session.ReadNativeFilename();
    const auto actual=Capture.Capture(filename);
    if (Session.ReadNativeFilename()!=filename) { throw std::runtime_error("Native config key changed during graphics read"); }
    if (actual.Values.size()!=Policy.Grant.Fields.size()) { throw std::logic_error("Graphics read does not match its approved field count"); }
    auto values=Codec.Decode(std::span(actual.Values).first(actual.Values.size()-1));
    values.push_back(actual.Values.back());
    return values;
}
std::vector<double> X86GraphicsTransaction::CaptureCatalog(std::uint32_t catalog) const {
    RequirePhase(Step::Idle);
    if (catalog==0) { return Capture.CaptureFullscreenModes(); }
    else if (catalog==1) { return Capture.CaptureWindowFacts(); }
    throw std::invalid_argument("Graphics catalog identity is not approved");
}
double X86GraphicsTransaction::ReadField(std::uint32_t field) const {
    RequirePhase(Step::Idle);
    if (field>=Policy.Grant.Fields.size()) { throw std::invalid_argument("Graphics read exceeds its approved field count"); }
    const double native=Capture.ReadField(field,Session);
    if (field+1==Policy.Grant.Fields.size()) {
        (void)Policy.Grant.Fields.back().Encode(native);
        return native;
    }
    return Codec.DecodeField(field,native);
}
void X86GraphicsTransaction::Preflight(const NativeEventPacket& request,std::span<const double> proposal) {
    RequirePhase(Step::Idle);
    if (request.EventId!=Policy.EventId) { throw std::invalid_argument("Graphics transaction received an unapproved event"); }
    auto session=Session.Capture();
    // The barrier validates its engine-thread binding before entering native code.
    // Finish queued drawing before requiring an idle renderer or querying D3D.
    Rendering.Flush();
    auto before=Capture.Capture(session.Filename);
    auto edits=Validator.BuildFromRequest(Codec,before.Values,request.Values(),proposal,Policy.DerivedTriggers);
    const auto mask=static_cast<std::uint32_t>(proposal[0]);
    auto incoming=Payload.Layout.BuildSelected(before.Payload,proposal.subspan(1),mask & Policy.PayloadMask);
    const auto display=Policy.Display(proposal);
    Settings.RequireReady(session,before.Payload,incoming,before.Scalar,proposal.subspan(1),mask);
    Display.RequireReady(before.Viewport,before.Renderer,display);
    Session.Require(session);
    State.emplace(request,std::move(session),std::move(before),std::vector<double>(proposal.begin(),proposal.end()),
        std::move(incoming),std::move(edits),display);
    Phase=Step::Prepared;
}
void X86GraphicsTransaction::Stage() {
    RequirePhase(Step::Prepared); Phase=Step::Staging;
    const auto& state=State.value();
    const auto values=std::span(state.Proposal).subspan(1);
    Settings.RequireReady(state.Session,state.Before.Payload,state.Incoming,state.Before.Scalar,values,static_cast<std::uint32_t>(state.Proposal[0]));
    Display.RequireReady(state.Before.Viewport,state.Before.Renderer,state.Display);
    Session.Stage(state.Session,state.Edits);
    Phase=Step::Staged;
}
void X86GraphicsTransaction::Apply() {
    RequirePhase(Step::Staged); Phase=Step::Applying;
    const auto& state=State.value();
    const auto mask=static_cast<std::uint32_t>(state.Proposal[0]);
    if (mask!=0) {
        Settings.Apply(state.Session,state.Before.Payload,state.Incoming,state.Before.Scalar,std::span(state.Proposal).subspan(1),mask);
        Display.Apply(state.Before.Viewport,state.Before.Renderer,state.Display);
    }
    Phase=Step::Applied;
}
void X86GraphicsTransaction::Verify() {
    RequirePhase(Step::Applied); Phase=Step::Verifying;
    auto& state=State.value();
    const auto values=std::span(state.Proposal).subspan(1);
    Settings.Verify(state.Session,state.Incoming,state.Before.Scalar,values,static_cast<std::uint32_t>(state.Proposal[0]));
    Display.Verify(state.Before.Viewport,state.Before.Renderer,state.Display);
    Capture.RequireRetained(state.Before,values[Policy.ScalarField]);
    auto actual=Capture.Capture(state.Session.Filename);
    if (actual.Payload!=state.Incoming || actual.Values.size()!=Policy.Grant.Fields.size() || actual.Values.back()!=values.back()) {
        throw std::runtime_error("Final graphics payload or auxiliary state differs from the request");
    }
    const std::size_t count=Policy.Grant.Fields.size()-1;
    const auto expectedMenu=Codec.Decode(values.first(count));
    (void)Codec.RequireBaseline(std::span(actual.Values).first(count),expectedMenu);
    Capture.RequireRetained(state.Before,values[Policy.ScalarField]);
    Session.Require(state.Session);
    state.Verified.emplace(std::move(actual));
    Phase=Step::Verified;
}
std::vector<double> X86GraphicsTransaction::Publish() {
    RequirePhase(Step::Verified); Phase=Step::Publishing;
    const auto& state=State.value();
    const auto& actual=state.Verified.value();
    auto values=Codec.Decode(std::span(actual.Values).first(actual.Values.size()-1));
    values.push_back(actual.Values.back());
    LastPublication.emplace(state.Request.EventId,state.Request.Ticket,state.Request.Generation,values);
    State.reset(); Phase=Step::Idle;
    return values;
}
const NativeEventPacket& X86GraphicsTransaction::PublishedState() const {
    if (std::this_thread::get_id()!=Owner) { throw std::logic_error("Graphics publication requires its native owner thread"); }
    if (!LastPublication) { throw std::logic_error("Graphics transaction has no verified publication"); }
    return *LastPublication;
}
}
