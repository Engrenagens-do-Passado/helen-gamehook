#include "X86MainImagePointerBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <limits>
#include <stdexcept>

namespace helen::script {
X86MainImagePointerBinding::X86MainImagePointerBinding(std::uint32_t rva)
    : Rva(rva), Owner(std::this_thread::get_id()) {
#if !defined(_M_IX86)
    throw std::runtime_error("Native pointer-slot ABI requires an x86 host");
#endif
}
X86MainImagePointerBinding X86MainImagePointerBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Pointer binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Pointer binding requires valid JSON"); }
    return Parse(*root);
}
X86MainImagePointerBinding X86MainImagePointerBinding::Parse(const JsonValue& value) {
    LiveProfileReader::Object(value, 1);
    return X86MainImagePointerBinding(static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "rva", 1, 4294967295.0)));
}
bool X86MainImagePointerBinding::IsReadableData(unsigned long protection) {
    return protection == PAGE_READONLY || protection == PAGE_READWRITE || protection == PAGE_WRITECOPY;
}
void* X86MainImagePointerBinding::Capture() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Pointer binding requires its owner thread"); }
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query pointer binding main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || Rva >= info.SizeOfImage || sizeof(std::uint32_t) > info.SizeOfImage - Rva ||
        info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Pointer slot exceeds main image extent");
    }
    const std::uintptr_t address = base + Rva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query pointer slot memory");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        !IsReadableData(region.Protect) || address < regionBase || address - regionBase >= region.RegionSize ||
        sizeof(std::uint32_t) > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Pointer slot is not wholly readable main-image data");
    }
    std::uint32_t receiver = 0;
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), &receiver, sizeof(receiver), &copied) ||
        copied != sizeof(receiver) || receiver == 0) {
        throw std::runtime_error("Required engine pointer is missing or unreadable");
    }
    void* const result = reinterpret_cast<void*>(static_cast<std::uintptr_t>(receiver));
    if (VirtualQuery(result, &region, sizeof(region)) != sizeof(region) || region.State != MEM_COMMIT || !IsReadableData(region.Protect)) {
        throw std::runtime_error("Required engine receiver does not begin in readable data");
    }
    return result;
}
void X86MainImagePointerBinding::RequireSame(void* expected) const {
    if (expected == nullptr) { throw std::invalid_argument("Pointer baseline must be present"); }
    if (Capture() != expected) { throw std::runtime_error("Engine pointer changed from required baseline"); }
}
}
