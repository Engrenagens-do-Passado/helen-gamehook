#include "MainImageThreadBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <limits>
#include <stdexcept>

namespace helen::script {
MainImageThreadBinding::MainImageThreadBinding(std::uint32_t initializedRva, std::uint32_t threadIdRva)
    : InitializedRva(initializedRva), ThreadIdRva(threadIdRva) {
    if (InitializedRva == ThreadIdRva || InitializedRva % 4 != 0 || ThreadIdRva % 4 != 0) {
        throw std::invalid_argument("Engine thread slots must be distinct aligned DWORDs");
    }
}
MainImageThreadBinding MainImageThreadBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Engine thread binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Engine thread binding requires valid JSON"); }
    return Parse(*root);
}
MainImageThreadBinding MainImageThreadBinding::Parse(const JsonValue& value) {
    LiveProfileReader::Object(value, 2);
    return MainImageThreadBinding(
        static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "initializedRva", 1, 4294967295.0)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "threadIdRva", 1, 4294967295.0)));
}
std::uint32_t MainImageThreadBinding::Read(std::uint32_t rva) {
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query engine thread main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || rva >= info.SizeOfImage || sizeof(std::uint32_t) > info.SizeOfImage - rva ||
        info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Engine thread slot exceeds main image extent");
    }
    const std::uintptr_t address = base + rva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query engine thread slot");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY) ||
        address < regionBase || address - regionBase >= region.RegionSize ||
        sizeof(std::uint32_t) > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Engine thread slot is not wholly readable main-image data");
    }
    std::uint32_t value;
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), &value, sizeof(value), &copied) ||
        copied != sizeof(value)) { throw std::runtime_error("Engine thread slot read failed"); }
    return value;
}
void MainImageThreadBinding::Require() const {
    const std::uint32_t initialized = Read(InitializedRva);
    const std::uint32_t thread = Read(ThreadIdRva);
    if (initialized == 0 || thread != GetCurrentThreadId()) {
        throw std::runtime_error("Engine thread is uninitialized or belongs to another thread");
    }
    if (Read(InitializedRva) != initialized || Read(ThreadIdRva) != thread) {
        throw std::runtime_error("Engine thread identity changed during validation");
    }
}
}
