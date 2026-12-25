#include "LiveScriptRuntime.h"
#include <algorithm>

namespace {
/** @brief Validates a native caller's readable terminated identifier without scanning beyond the approved 128-byte budget. */
bool IsIdentifier(const char* value) noexcept {
    if (!value || value[0] == '\0') { return false; }
    for (unsigned index = 0; index <= 128; ++index) {
        if (value[index] == '\0') { return true; }
    }
    return false;
}
}
/** @brief Queues a native event without waiting: 0 accepted, 1 busy, 2 closed, 3 wrong thread, 4 invalid, 5 native exception. Pointer buffers must be caller-owned and readable. */
extern "C" __declspec(dllexport) unsigned __stdcall HelenLiveSubmitA(const char* profile, const char* event,
    const double* values, unsigned count, std::uint64_t* ticket) noexcept {
    helen::LiveScriptRuntime* runtime = helen::LiveScriptRuntime::Current();
    if (!runtime) { return 2; }
    if (!runtime->IsProducer()) { return 3; }
    if (!IsIdentifier(profile) || !IsIdentifier(event) || !ticket || count > 64 || (count != 0 && !values)) { return 4; }
    helen::script::PreparedLivePack* session = runtime->Find(profile);
    if (!session) { return 4; }
    try { return static_cast<unsigned>(session->TrySubmit(event, std::span<const double>(values, count), *ticket)); }
    catch (...) { return 5; }
}
/** @brief Consumes one completion into a required 64-double native buffer; false leaves outputs unchanged for invalid callers or absent completion. Never waits. */
extern "C" __declspec(dllexport) BOOL __stdcall HelenLiveTakeA(const char* profile, unsigned* event,
    std::uint64_t* ticket, std::uint64_t* generation, double* values, unsigned capacity, unsigned* count) noexcept {
    helen::LiveScriptRuntime* runtime = helen::LiveScriptRuntime::Current();
    if (!runtime || !runtime->IsProducer() || !IsIdentifier(profile) || !event || !ticket || !generation || !values || capacity != 64 || !count) { return FALSE; }
    helen::script::PreparedLivePack* session = runtime->Find(profile);
    if (!session) { return FALSE; }
    try {
        const auto completion = session->TakeCompletion();
        if (!completion) { return FALSE; }
        std::copy(completion->Values().begin(), completion->Values().end(), values);
        *event = completion->EventId;
        *ticket = completion->Ticket;
        *generation = completion->Generation;
        *count = completion->Count;
        return TRUE;
    } catch (...) { return FALSE; }
}
/** @brief Borrows the completion notification for native scheduling, not script access or synchronous menu waits; caller must not close it. */
extern "C" __declspec(dllexport) HANDLE __stdcall HelenLiveCompletionEventA(const char* profile) noexcept {
    helen::LiveScriptRuntime* runtime = helen::LiveScriptRuntime::Current();
    if (!runtime || !runtime->IsProducer() || !IsIdentifier(profile)) { return nullptr; }
    helen::script::PreparedLivePack* session = runtime->Find(profile);
    return session ? session->CompletionEvent() : nullptr;
}
#pragma comment(linker, "/EXPORT:HelenLiveSubmitA=_HelenLiveSubmitA@20")
#pragma comment(linker, "/EXPORT:HelenLiveTakeA=_HelenLiveTakeA@28")
#pragma comment(linker, "/EXPORT:HelenLiveCompletionEventA=_HelenLiveCompletionEventA@4")
