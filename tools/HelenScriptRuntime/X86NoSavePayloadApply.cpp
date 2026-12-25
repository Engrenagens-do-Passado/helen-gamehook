#include "X86NoSavePayloadApply.h"
#include "LiveProfileReader.h"
#include "WritableData.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86NoSavePayloadApply::X86NoSavePayloadApply(MainImageCodeBinding entry, MainImageThreadBinding engineThread,
    std::uint32_t receiverRva, std::size_t receiverBytes, std::size_t payloadBytes)
    : Entry(std::move(entry)), EngineThread(std::move(engineThread)), ReceiverRva(receiverRva),
      ReceiverBytes(receiverBytes), PayloadBytes(payloadBytes), Owner(std::this_thread::get_id()) {
#if !defined(_M_IX86)
    throw std::runtime_error("No-save payload Apply requires an x86 host");
#endif
}
X86NoSavePayloadApply X86NoSavePayloadApply::Parse(std::string_view json, MainImageThreadBinding engineThread) {
    if (json.empty() || json.size() > 8192) { throw std::invalid_argument("Payload Apply descriptor exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Payload Apply requires valid JSON"); }
    LiveProfileReader::Object(*root, 3);
    const JsonValue& receiver = LiveProfileReader::Member(*root, "receiver");
    LiveProfileReader::Object(receiver, 2);
    return X86NoSavePayloadApply(MainImageCodeBinding::Parse(LiveProfileReader::Member(*root, "entry")), std::move(engineThread),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(receiver, "rva", 1, 4294967295.0)),
        static_cast<std::size_t>(LiveProfileReader::Integer(receiver, "byteSize", 1, 65536)),
        static_cast<std::size_t>(LiveProfileReader::Integer(*root, "payloadBytes", 4, 65536)));
}
void* X86NoSavePayloadApply::RequireReceiver() const {
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query payload Apply main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || ReceiverRva >= info.SizeOfImage || ReceiverBytes > info.SizeOfImage - ReceiverRva ||
        info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Payload Apply receiver exceeds main image extent");
    }
    const std::uintptr_t address = base + ReceiverRva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query payload Apply receiver");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        !IsWritableData(region) || address < regionBase || address - regionBase >= region.RegionSize ||
        ReceiverBytes > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Payload Apply receiver is not wholly ordinary writable main-image data");
    }
    return reinterpret_cast<void*>(address);
}
void X86NoSavePayloadApply::RequireInput(std::span<const std::byte> payload) const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Payload Apply requires its owner thread"); }
    if (payload.size() != PayloadBytes) { throw std::invalid_argument("Payload Apply requires exact approved input size"); }
}
void X86NoSavePayloadApply::RequireReady(std::span<const std::byte> payload) const {
    RequireInput(payload);
#if defined(_M_IX86)
    (void)Entry.Resolve();
    (void)RequireReceiver();
    EngineThread.Require();
#else
    throw std::runtime_error("No-save payload Apply requires an x86 host");
#endif
}
void X86NoSavePayloadApply::Apply(std::span<const std::byte> payload) const {
    RequireInput(payload);
#if defined(_M_IX86)
    const std::uintptr_t entry = Entry.Resolve();
    void* const receiver = RequireReceiver();
    EngineThread.Require();
    /** @brief Fixed x86 receiver/payload/save ABI; the caller cannot choose the final zero argument. */
    using ApplySettings = void(__thiscall*)(void*, const void*, int);
    reinterpret_cast<ApplySettings>(entry)(receiver, payload.data(), 0);
    EngineThread.Require();
#else
    throw std::runtime_error("No-save payload Apply requires an x86 host");
#endif
}
}
