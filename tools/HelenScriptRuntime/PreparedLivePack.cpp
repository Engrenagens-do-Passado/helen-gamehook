#include "PreparedLivePack.h"
#include "ScriptAssetReader.h"
#include "OwnerTransactionFactory.h"
#include <HelenHook/RuntimeLayout.h>
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/PrimitiveRecordCodec.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <userenv.h>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace helen::script {
std::unique_ptr<PreparedLivePack> PreparedLivePack::Create(const RuntimeLayout& layout, const LoadedBuildPack& pack,
    RuntimeValueStore& values, const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing,
    OwnerTransactionFactory* ownerFactory) {
    if (pack.Build.LiveScriptIds.size() != 1) { throw std::invalid_argument("Prepared live pack requires one explicit profile request"); }
    const std::string& id = pack.Build.LiveScriptIds[0];
    if (id.empty() || id.size() > 128 || id.front() == '.' ||
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Prepared live profile request is not a safe identifier");
    }
    const LiveScriptProfile profile = LiveScriptProfile::Parse(
        ScriptAssetReader::Read(layout.ConfigDirectory / "live-profiles" / (id + ".json"), 65536));
    BoundLivePack::RequireProfileOwnership(profile, pack);
    auto mailbox = std::make_unique<NativeEventMailbox>();
    std::vector<std::unique_ptr<ApprovedOwnerTransaction>> transactions;
    for (const LiveEventProfile& event : profile.Events) {
        if (const auto* grant = std::get_if<LiveOwnerGrant>(&event.Target)) {
            if (!ownerFactory) { throw std::invalid_argument("Owner transaction profile requires a native recipe factory"); }
            auto transaction = ownerFactory->Create(pack, *grant, *mailbox);
            if (!transaction || !transaction->UsesSource(*mailbox)) {
                throw std::invalid_argument("Prepared recipe requires an implementation bound to its own source mailbox");
            }
            transactions.push_back(std::move(transaction));
        }
    }
    auto bound = BoundLivePack::Create(profile, pack, values, resolver, routing, std::move(transactions));
    std::string source = ScriptAssetReader::Read(pack.PackDirectory / profile.Source, 65536);
    auto image = std::make_unique<PinnedWorkerImage>(layout.HelenRoot / profile.Worker, profile.WorkerSha256);
#ifdef HELEN_PROTON_WORKER
    PrincipalOwner principal(profile.WorkerSha256);
#else
    const std::wstring name(profile.ContainerName.begin(), profile.ContainerName.end());
    PSID raw = nullptr;
    const HRESULT result = DeriveAppContainerSidFromAppContainerName(name.c_str(), &raw);
    if (FAILED(result)) { throw std::system_error(result, std::system_category(), "Derive installed live container identity"); }
    PrincipalOwner principal(raw, FreeSid);
#endif
    return std::unique_ptr<PreparedLivePack>(new PreparedLivePack(std::move(mailbox), std::move(bound), std::move(image), std::move(principal),
        std::move(source), values, pack.Build.ExternalInterface));
}
PreparedLivePack::PreparedLivePack(std::unique_ptr<NativeEventMailbox> mailbox, std::unique_ptr<BoundLivePack> bound, std::unique_ptr<PinnedWorkerImage> image,
    PrincipalOwner principal, std::string source, const RuntimeValueStore& values, std::shared_ptr<const X86ExternalInterfaceDefinition> interfaceDefinition)
    : Owner(GetCurrentThreadId()), Mailbox(std::move(mailbox)), Bound(std::move(bound)), Image(std::move(image)), Principal(std::move(principal)),
      Source(std::move(source)), Values(values), Interface(std::move(interfaceDefinition)),
#ifdef HELEN_PROTON_WORKER
      Supervisor(*Mailbox, *Image, Principal, Bound->Contracts(), &Bound->Target(), Bound.get()) {}
#else
      Supervisor(*Mailbox, *Image, Principal.get(), Bound->Contracts(), &Bound->Target(), Bound.get()) {}
#endif
std::size_t PreparedLivePack::PumpOwnerTransactions() {
    if (GetCurrentThreadId() != Owner || State() != LiveSupervisorState::Ready) {
        throw std::logic_error("Prepared native execution requires its ready owner thread");
    }
    return Bound->PumpOwnerTransactions();
}
void PreparedLivePack::Start() { Supervisor.Start(Source); }
void PreparedLivePack::Stop() { Supervisor.Stop(); }
NativeSubmitStatus PreparedLivePack::TrySubmit(std::string_view name, std::span<const double> values, std::uint64_t& ticket) {
    if (GetCurrentThreadId() != Owner) { return NativeSubmitStatus::WrongThread; }
    if (State() != LiveSupervisorState::Ready) { return NativeSubmitStatus::Closed; }
    const LiveEventProfile* event = Bound->FindEvent(name);
    if (!event) { return NativeSubmitStatus::Invalid; }
    try { event->Contract.ValidateInputs(values); }
    catch (const std::invalid_argument&) { return NativeSubmitStatus::Invalid; }
    if (MenuTicket) { return NativeSubmitStatus::Busy; }
    return Mailbox->TrySubmit(event->Contract.Id(), values, ticket);
}
std::optional<NativeEventPacket> PreparedLivePack::TakeCompletion() {
    const auto completion = TakeOutcome();
    if (!completion) { return std::nullopt; }
    if (completion->Outcome != NativeOperationOutcome::Succeeded) { std::rethrow_exception(completion->Failure); }
    return completion->Packet;
}
std::optional<NativeEventCompletion> PreparedLivePack::TakeOutcome() {
    const auto completion = Mailbox->TakeOutcome();
    if (completion && MenuTicket) {
        if (completion->Packet.Ticket != *MenuTicket) { throw std::logic_error("Menu completion ownership mismatch"); }
        MenuTicket.reset();
        MenuFailureCause = completion->Failure;
        if (completion->Outcome == NativeOperationOutcome::Succeeded) { MenuStatus = LiveMenuStatus::Applied; }
        else if (completion->Outcome == NativeOperationOutcome::Rejected) { MenuStatus = LiveMenuStatus::Rejected; }
        else { MenuStatus = LiveMenuStatus::Locked; }
    }
    return completion;
}
std::exception_ptr PreparedLivePack::MenuFailure() const {
    if (GetCurrentThreadId() != Owner) { throw std::logic_error("Menu diagnostics require the native producer thread"); }
    return MenuFailureCause;
}
NativeSubmitStatus PreparedLivePack::SubmitMenu(std::string_view name, std::span<const double> values) {
    const LiveEventProfile* event = Bound->FindEvent(name);
    if (!event) { return NativeSubmitStatus::Invalid; }
    try { event->Contract.ValidateInputs(values); }
    catch (const std::invalid_argument&) { return NativeSubmitStatus::Invalid; }
    if (MenuTicket || Mailbox->HasOutstanding()) { return NativeSubmitStatus::Busy; }
    std::uint64_t ticket = 0;
    const NativeSubmitStatus status = TrySubmit(name, values, ticket);
    if (status == NativeSubmitStatus::Accepted) {
        MenuTicket = ticket;
        MenuStatus = LiveMenuStatus::Pending;
        MenuFailureCause = nullptr;
    }
    return status;
}
LiveMenuStatus PreparedLivePack::ReadMenuStatus() {
    if (State() == LiveSupervisorState::Failed) { return LiveMenuStatus::Failed; }
    if (State() != LiveSupervisorState::Ready) { return LiveMenuStatus::Unavailable; }
    if (MenuTicket) { (void)TakeOutcome(); }
    // Recheck because the supervisor may have failed while the completion was read.
    if (State() == LiveSupervisorState::Failed) { return LiveMenuStatus::Failed; }
    return MenuStatus;
}
const LiveMenuProfile* PreparedLivePack::MenuApproval() const noexcept { return Bound->Profile.Menu ? &*Bound->Profile.Menu : nullptr; }
bool PreparedLivePack::TryDispatchMenu(std::string_view name, std::span<const std::byte> arguments,
    unsigned count, std::span<std::byte> result) {
    if (!Bound->Profile.Menu) { return false; }
    const LiveMenuBinding* selected = nullptr;
    for (const LiveMenuBinding& binding : Bound->Profile.Menu->Bindings) {
        if (binding.Name == name) { selected = &binding; break; }
    }
    if (!selected) { return false; }
    if (GetCurrentThreadId() != Owner ||
        (selected->Kind != LiveMenuBinding::Operation::Status && State() != LiveSupervisorState::Ready)) {
        throw std::logic_error("Menu dispatch requires the ready session's native producer thread");
    }
    if (!Interface) { throw std::logic_error("Bound menu has no retained interface layout"); }
    if (count > 64 || arguments.size() != count * Interface->Arguments.RecordSize || result.size() != Interface->Result.RecordSize) {
        throw std::invalid_argument("Menu numeric buffers do not match the approved layout and count");
    }
    std::array<std::byte, 256> temporary{};
    const std::span<std::byte> encoded = std::span<std::byte>(temporary).first(result.size());
    std::copy(result.begin(), result.end(), encoded.begin());
    if (!PrimitiveRecordCodec::WriteNumber(encoded, Interface->Result, 0)) {
        throw std::invalid_argument("Menu result is not an unowned or numeric primitive");
    }
    double returned;
    if (selected->Kind == LiveMenuBinding::Operation::ReadScalar) {
        if (count != 0) { throw std::invalid_argument("Menu scalar read requires zero arguments"); }
        const std::optional<double> value = Values.TryGetDouble(selected->Target.value());
        if (!value || !std::isfinite(*value)) { throw std::runtime_error("Approved menu scalar is unavailable or nonfinite"); }
        returned = *value;
    } else if (selected->Kind==LiveMenuBinding::Operation::ReadOwnerState) {
        if (count!=0) { throw std::invalid_argument("Menu native read requires zero arguments"); }
        returned=Bound->ReadOwnerField(selected->Target.value(),selected->Field.value());
    } else if (selected->Kind==LiveMenuBinding::Operation::CaptureOwnerCatalog) {
        if (count!=0) { throw std::invalid_argument("Menu catalog capture requires zero arguments"); }
        returned=static_cast<double>(Bound->CaptureOwnerCatalog(selected->Target.value(),selected->Field.value()));
    } else if (selected->Kind==LiveMenuBinding::Operation::ReadOwnerCatalog) {
        if (count!=1) { throw std::invalid_argument("Menu catalog read requires one numeric index"); }
        const std::optional<double> index=PrimitiveRecordCodec::ReadNumber(arguments,Interface->Arguments);
        if (!index || !std::isfinite(*index) || *index<0 || *index>131071 || std::floor(*index)!=*index) {
            throw std::invalid_argument("Menu catalog index is outside its bounded integer domain");
        }
        returned=Bound->ReadOwnerCatalogValue(selected->Target.value(),selected->Field.value(),static_cast<std::uint32_t>(*index));
    } else if (selected->Kind == LiveMenuBinding::Operation::Status || selected->Kind == LiveMenuBinding::Operation::Cancel) {
        if (count != 0) { throw std::invalid_argument("Menu lifecycle operation requires zero arguments"); }
        if (selected->Kind == LiveMenuBinding::Operation::Cancel) { (void)AdvanceGeneration(); }
        returned = static_cast<double>(ReadMenuStatus());
    } else {
        std::array<double, 64> decoded{};
        for (unsigned index = 0; index < count; ++index) {
            const std::optional<double> number = PrimitiveRecordCodec::ReadNumber(
                arguments.subspan(index * Interface->Arguments.RecordSize, Interface->Arguments.RecordSize), Interface->Arguments);
            if (!number) { throw std::invalid_argument("Menu argument is not a finite numeric primitive"); }
            decoded[index] = *number;
        }
        returned = static_cast<double>(SubmitMenu(selected->Target.value(), std::span<const double>(decoded).first(count)));
    }
    if (!PrimitiveRecordCodec::WriteNumber(encoded, Interface->Result, returned)) {
        throw std::logic_error("Validated menu result could not encode the native response");
    }
    std::copy(encoded.begin(), encoded.end(), result.begin());
    return true;
}
std::uint64_t PreparedLivePack::AdvanceGeneration() {
    const std::uint64_t generation = Mailbox->AdvanceGeneration();
    MenuTicket.reset();
    MenuStatus = LiveMenuStatus::Cancelled;
    MenuFailureCause = nullptr;
    // All results currently visible are from the revoked generation. No new producer submission can interleave here.
    (void)Mailbox->TakeCompletion();
    return generation;
}
LiveSupervisorState PreparedLivePack::State() const noexcept { return Supervisor.State(); }
std::string_view PreparedLivePack::FailureMessage() const noexcept { return Supervisor.FailureMessage(); }
HANDLE PreparedLivePack::CompletionEvent() const noexcept { return Mailbox->CompletionEvent(); }
HANDLE PreparedLivePack::StopEvent() const noexcept { return Mailbox->StopEvent(); }
}
