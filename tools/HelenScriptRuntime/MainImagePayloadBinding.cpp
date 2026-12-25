#include "MainImagePayloadBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
MainImagePayloadBinding::MainImagePayloadBinding(std::uint32_t rva, Int32PayloadLayout layout, MainImageThreadBinding engineThread)
    : Rva(rva), EngineThread(std::move(engineThread)), Layout(std::move(layout)) {}
MainImagePayloadBinding MainImagePayloadBinding::Parse(std::string_view json, Int32PayloadLayout layout, MainImageThreadBinding engineThread) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Payload source exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Payload source requires valid JSON"); }
    LiveProfileReader::Object(*root, 1);
    return MainImagePayloadBinding(static_cast<std::uint32_t>(LiveProfileReader::Integer(*root, "rva", 1, 4294967295.0)),
        std::move(layout), std::move(engineThread));
}
std::vector<std::byte> MainImagePayloadBinding::Capture() const {
    EngineThread.Require();
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query payload main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || Rva >= info.SizeOfImage || Layout.ByteSize > info.SizeOfImage - Rva ||
        info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Payload exceeds main image extent");
    }
    const std::uintptr_t address = base + Rva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query payload memory");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY) ||
        address < regionBase || address - regionBase >= region.RegionSize || Layout.ByteSize > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Payload is not wholly readable main-image data");
    }
    std::vector<std::byte> bytes(Layout.ByteSize);
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), bytes.data(), bytes.size(), &copied) ||
        copied != bytes.size()) { throw std::runtime_error("Payload capture was incomplete"); }
    EngineThread.Require();
    return bytes;
}
}
