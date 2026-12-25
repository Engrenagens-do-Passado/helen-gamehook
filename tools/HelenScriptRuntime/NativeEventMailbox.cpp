#include "NativeEventMailbox.h"
#include <limits>
#include <stdexcept>
#include <system_error>

namespace helen::script {
NativeEventMailbox::NativeEventMailbox() : Producer(GetCurrentThreadId()),RequestsReady(CreateSignal(false)),
    ResultsReady(CreateSignal(false)),Stopped(CreateSignal(true)) {
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free && std::atomic<std::uint64_t>::is_always_lock_free &&
        std::atomic<DWORD>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);
}
HANDLE NativeEventMailbox::CreateSignal(bool manualReset) {
    HANDLE event=CreateEventW(nullptr,manualReset?TRUE:FALSE,FALSE,nullptr);
    if (!event) { throw std::system_error(GetLastError(),std::system_category(),"Create native mailbox signal"); }
    return event;
}
void NativeEventMailbox::Signal(HANDLE event) {
    if (!SetEvent(event)) { throw std::system_error(GetLastError(),std::system_category(),"Signal native mailbox"); }
}
void NativeEventMailbox::RequireProducer() const {
    if (GetCurrentThreadId()!=Producer) { throw std::logic_error("Native mailbox requires its game producer thread"); }
}
void NativeEventMailbox::RequireSupervisor() const {
    if (GetCurrentThreadId()!=Supervisor.load(std::memory_order_acquire)) { throw std::logic_error("Native mailbox requires its bound supervisor thread"); }
}
void NativeEventMailbox::BindSupervisor() {
    const DWORD current=GetCurrentThreadId();
    DWORD expected=0;
    if (current==Producer || !Supervisor.compare_exchange_strong(expected,current,std::memory_order_acq_rel)) {
        throw std::logic_error("Native mailbox supervisor must be a distinct one-time binding");
    }
}
NativeSubmitStatus NativeEventMailbox::TrySubmit(std::uint32_t eventId,std::span<const double> values,std::uint64_t& ticket) {
    if (GetCurrentThreadId()!=Producer) { return NativeSubmitStatus::WrongThread; }
    if (Closed.load(std::memory_order_acquire)) { return NativeSubmitStatus::Closed; }
    if (!NativeEventPacket::IsValid(eventId,values)) { return NativeSubmitStatus::Invalid; }
    if (Outstanding.load(std::memory_order_acquire)>=Capacity) { return NativeSubmitStatus::Busy; }
    if (LastTicket==std::numeric_limits<std::uint64_t>::max()) { Close(); return NativeSubmitStatus::Closed; }
    const std::uint32_t written=RequestWritten.load(std::memory_order_relaxed);
    const std::uint32_t read=RequestRead.load(std::memory_order_acquire);
    if (written-read>=Capacity) { return NativeSubmitStatus::Busy; }
    Requests[written%Capacity].emplace(eventId,LastTicket+1,Generation(),values);
    Outstanding.fetch_add(1,std::memory_order_acq_rel);
    RequestWritten.store(written+1,std::memory_order_release);
    ticket=++LastTicket;
    Signal(RequestsReady.Get());
    return NativeSubmitStatus::Accepted;
}
std::optional<NativeEventPacket> NativeEventMailbox::TakeRequest() {
    RequireSupervisor();
    if (Processing.has_value()) { throw std::logic_error("Native supervisor already owns an active request"); }
    for (std::uint32_t scanned=0; scanned<Capacity; ++scanned) {
        if (Closed.load(std::memory_order_acquire)) { return std::nullopt; }
        const std::uint32_t read=RequestRead.load(std::memory_order_relaxed);
        if (read==RequestWritten.load(std::memory_order_acquire)) { return std::nullopt; }
        const NativeEventPacket packet=*Requests[read%Capacity];
        Requests[read%Capacity].reset();
        RequestRead.store(read+1,std::memory_order_release);
        if (packet.Generation!=Generation()) { Outstanding.fetch_sub(1,std::memory_order_acq_rel); continue; }
        Processing.emplace(packet);
        return packet;
    }
    return std::nullopt;
}
bool NativeEventMailbox::Publish(std::span<const double> values) {
    RequireSupervisor();
    if (!Processing.has_value()) { throw std::logic_error("Native proposal has no active request"); }
    return PublishOutcome(NativeEventCompletion(NativeEventPacket(Processing->EventId,Processing->Ticket,Processing->Generation,values)));
}
bool NativeEventMailbox::PublishFailure(NativeOperationOutcome outcome, std::exception_ptr failure) {
    RequireSupervisor();
    if (!Processing) { throw std::logic_error("Native failure has no active request"); }
    return PublishOutcome(NativeEventCompletion(*Processing,outcome,std::move(failure)));
}
bool NativeEventMailbox::PublishOutcome(const NativeEventCompletion& completion) {
    if (Closed.load(std::memory_order_acquire) || Processing->Generation!=Generation()) {
        DiscardRevoked();
        return false;
    }
    const std::uint32_t written=ResultWritten.load(std::memory_order_relaxed);
    if (written-ResultRead.load(std::memory_order_acquire)>=Capacity) { throw std::logic_error("Native result capacity invariant failed"); }
    Results[written%Capacity].emplace(completion);
    Processing.reset();
    ResultWritten.store(written+1,std::memory_order_release);
    Signal(ResultsReady.Get());
    return true;
}
void NativeEventMailbox::DiscardRevoked() {
    RequireSupervisor();
    if (!Processing) { throw std::logic_error("Revocation has no active native request"); }
    if (!IsClosed() && Processing->Generation == Generation()) {
        throw std::logic_error("Current native request cannot be discarded as revoked");
    }
    Processing.reset();
    Outstanding.fetch_sub(1,std::memory_order_acq_rel);
}
std::optional<NativeEventPacket> NativeEventMailbox::TakeCompletion() {
    const auto completion = TakeOutcome();
    if (!completion) { return std::nullopt; }
    if (completion->Outcome != NativeOperationOutcome::Succeeded) { std::rethrow_exception(completion->Failure); }
    return completion->Packet;
}
std::optional<NativeEventCompletion> NativeEventMailbox::TakeOutcome() {
    RequireProducer();
    for (std::uint32_t scanned=0; scanned<Capacity; ++scanned) {
        if (Closed.load(std::memory_order_acquire)) { return std::nullopt; }
        const std::uint32_t read=ResultRead.load(std::memory_order_relaxed);
        if (read==ResultWritten.load(std::memory_order_acquire)) { return std::nullopt; }
        const NativeEventCompletion completion=*Results[read%Capacity];
        Results[read%Capacity].reset();
        ResultRead.store(read+1,std::memory_order_release);
        Outstanding.fetch_sub(1,std::memory_order_acq_rel);
        if (completion.Packet.Generation!=Generation()) { continue; }
        return completion;
    }
    return std::nullopt;
}
std::uint64_t NativeEventMailbox::AdvanceGeneration() {
    RequireProducer();
    if (Closed.load(std::memory_order_acquire)) { throw std::logic_error("Closed native mailbox has no replaceable context"); }
    const std::uint64_t current=Generation();
    if (current==std::numeric_limits<std::uint64_t>::max()) { Close(); throw std::overflow_error("Native context generation exhausted"); }
    ContextGeneration.store(current+1,std::memory_order_release);
    Signal(RequestsReady.Get());
    return current+1;
}
bool NativeEventMailbox::HasOutstanding() {
    RequireProducer();
    // A result can be published concurrently with generation revocation. Reclaim it here without consuming current native work.
    for (std::uint32_t scanned = 0; scanned < Capacity; ++scanned) {
        const std::uint32_t read = ResultRead.load(std::memory_order_relaxed);
        if (read == ResultWritten.load(std::memory_order_acquire) || Results[read % Capacity]->Packet.Generation == Generation()) { break; }
        Results[read % Capacity].reset();
        ResultRead.store(read + 1, std::memory_order_release);
        Outstanding.fetch_sub(1, std::memory_order_acq_rel);
    }
    return Outstanding.load(std::memory_order_acquire) != 0;
}
std::uint64_t NativeEventMailbox::Generation() const noexcept { return ContextGeneration.load(std::memory_order_acquire); }
bool NativeEventMailbox::IsClosed() const noexcept { return Closed.load(std::memory_order_acquire); }
void NativeEventMailbox::Close() { Closed.store(true,std::memory_order_release); Signal(Stopped.Get()); }
HANDLE NativeEventMailbox::RequestEvent() const noexcept { return RequestsReady.Get(); }
HANDLE NativeEventMailbox::CompletionEvent() const noexcept { return ResultsReady.Get(); }
HANDLE NativeEventMailbox::StopEvent() const noexcept { return Stopped.Get(); }
}
