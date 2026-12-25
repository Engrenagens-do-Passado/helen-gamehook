#include "LiveScriptRuntime.h"
#include <HelenHook/PrimitiveRecordCodec.h>
#include <HelenHook/Log.h>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Original x86 vtable ABI; native engine arguments remain borrowed and are never converted for stock calls. */
using OriginalMethod = void (__thiscall*)(void*, void*, const char*, const void*, unsigned);

/** @brief Records bounded submit/terminal evidence without consuming completions or changing operation state; read and pending callbacks remain silent. */
void LogOperation(helen::script::PreparedLivePack& owner,const char* name,
    const helen::X86ExternalInterfaceDefinition& definition,std::span<const std::byte> input,
    unsigned count,std::span<const std::byte> result) {
    const auto* approval=owner.MenuApproval();
    if (!approval) { return; }
    for (const auto& binding : approval->Bindings) {
        if (binding.Name!=name) { continue; }
        const bool submit=binding.Kind==helen::script::LiveMenuBinding::Operation::Submit;
        const bool status=binding.Kind==helen::script::LiveMenuBinding::Operation::Status;
        if (!submit && !status) { return; }
        const auto value=helen::PrimitiveRecordCodec::ReadNumber(result,definition.Result);
        if (!value || (status && *value<2)) { return; }
        helen::Logf(L"[script-menu] operation=%hs result=%.0f workerState=%u",name,*value,static_cast<unsigned>(owner.State()));
        if (submit) {
            for (unsigned index=0; index<count; ++index) {
                const auto argument=helen::PrimitiveRecordCodec::ReadNumber(input.subspan(index*definition.Arguments.RecordSize,definition.Arguments.RecordSize),definition.Arguments);
                if (argument) { helen::Logf(L"[script-menu] argument[%u]=%.17g",index,*argument); }
            }
        }
        const auto failure=owner.MenuFailure();
        if (failure) {
            try { std::rethrow_exception(failure); }
            catch (const std::exception& error) { helen::Logf(L"[script-menu] native operation failure: %.1024hs",error.what()); }
            catch (...) { helen::Log(L"[script-menu] native operation failure: unknown exception"); }
        }
        const auto message=owner.FailureMessage();
        if (!message.empty()) { helen::Logf(L"[script-menu] worker failure: %.*hs",static_cast<int>(message.size()),message.data()); }
        return;
    }
}

/** @brief Resolves only bounded approved names; null or overlong stock names remain unowned and unchanged. */
helen::script::PreparedLivePack* FindOwner(helen::LiveScriptRuntime& runtime, const char* name) noexcept {
    if (!name) { return nullptr; }
    for (std::size_t length = 0; length <= 128; ++length) {
        if (name[length] == '\0') { return runtime.FindMenu(std::string_view(name, length)); }
    }
    return nullptr;
}

/** @brief Forwards to the pack-described original vtable slot without imposing owned-callback shape restrictions. */
void ForwardStock(const helen::X86ExternalInterfaceDefinition& definition, void* handler, void* movie,
    const char* name, const void* arguments, unsigned count) {
    if (!handler) { throw std::invalid_argument("Numeric menu stock forwarding requires the original handler"); }
    const OriginalMethod* table = *static_cast<const OriginalMethod* const*>(handler);
    if (!table || !table[definition.OriginalMethodIndex]) { throw std::runtime_error("Numeric menu original vtable method is absent"); }
    table[definition.OriginalMethodIndex](handler, movie, name, arguments, count);
}
}

/** @brief Generic x86 callback diversion; approved names use native script admission, all others retain exact stock thiscall behavior. */
extern "C" __declspec(dllexport) void __fastcall HelenMenuDispatch(void* handler, void*, void* movie,
    const char* name, const void* arguments, unsigned count) noexcept(false) {
    static_assert(sizeof(void*) == 4, "The numeric vtable diversion requires the declared x86 ABI");
    helen::LiveScriptRuntime* runtime = helen::LiveScriptRuntime::Current();
    if (!runtime || !runtime->MenuInterface()) {
        throw std::logic_error("Numeric menu hook was invoked without a published interface owner");
    }
    const helen::X86ExternalInterfaceDefinition& definition = *runtime->MenuInterface();
    helen::script::PreparedLivePack* owner = FindOwner(*runtime, name);
    if (!owner) {
        ForwardStock(definition, handler, movie, name, arguments, count);
        return;
    }
    try {
        if (!movie || count > 64 || (count != 0 && !arguments)) { throw std::invalid_argument("Numeric menu callback buffers are absent or exceed their count bound"); }
        const std::size_t argumentBytes = count * definition.Arguments.RecordSize;
        const std::uintptr_t movieAddress = reinterpret_cast<std::uintptr_t>(movie);
        const std::uintptr_t argumentAddress = reinterpret_cast<std::uintptr_t>(arguments);
        if (movieAddress > std::numeric_limits<std::uintptr_t>::max() - definition.ResultOffset - definition.Result.RecordSize ||
            argumentAddress > std::numeric_limits<std::uintptr_t>::max() - argumentBytes) {
            throw std::invalid_argument("Numeric menu callback address extent overflowed");
        }
        const std::span<const std::byte> input(static_cast<const std::byte*>(arguments), argumentBytes);
        const std::span<std::byte> result(reinterpret_cast<std::byte*>(movieAddress + definition.ResultOffset), definition.Result.RecordSize);
        if (!owner->TryDispatchMenu(name, input, count, result)) { throw std::logic_error("Numeric menu callback lost its prebound owner"); }
        LogOperation(*owner,name,definition,input,count,result);
    } catch (const std::exception& error) {
        helen::Logf(L"[script-menu] Owned callback rejected: %hs", error.what());
    } catch (...) {
        helen::Log(L"[script-menu] Owned callback failed with an unknown native exception");
    }
}

#pragma comment(linker, "/EXPORT:HelenMenuDispatch=@HelenMenuDispatch@24")
