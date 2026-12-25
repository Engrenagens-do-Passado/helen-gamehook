#include "X86VtableBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86VtableBinding::X86VtableBinding(std::uint32_t rva, std::vector<X86VtableEntry> entries)
    : Rva(rva), Entries(std::move(entries)) {
#if !defined(_M_IX86)
    throw std::runtime_error("Vtable layout requires an x86 host");
#endif
}
X86VtableBinding X86VtableBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 8192) { throw std::invalid_argument("Vtable binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Vtable binding requires valid JSON"); }
    return Parse(*root);
}
X86VtableBinding X86VtableBinding::Parse(const JsonValue& value) {
    LiveProfileReader::Object(value, 2);
    const auto rva = static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "rva", 1, 4294967295.0));
    const auto& source = LiveProfileReader::Array(value, "entries", 16);
    if (source.empty()) { throw std::invalid_argument("Vtable binding requires method entries"); }
    std::set<std::uint32_t> offsets;
    std::vector<X86VtableEntry> entries;
    for (const JsonValue& entry : source) {
        LiveProfileReader::Object(entry, 2);
        const auto offset = static_cast<std::uint32_t>(LiveProfileReader::Integer(entry, "offset", 0, 4096));
        if (offset % 4 != 0 || !offsets.insert(offset).second) { throw std::invalid_argument("Vtable slots must be aligned and unique"); }
        entries.push_back({offset, static_cast<std::uint32_t>(LiveProfileReader::Integer(entry, "rva", 1, 4294967295.0))});
    }
    return X86VtableBinding(rva, std::move(entries));
}
void X86VtableBinding::Require(const void* object) const {
    if (object == nullptr) { throw std::invalid_argument("Vtable check requires a live native object"); }
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query vtable main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || Rva >= info.SizeOfImage || info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Vtable lies outside the approved main image");
    }
    std::uint32_t table = 0;
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), object, &table, sizeof(table), &copied) || copied != sizeof(table) || table != base + Rva) {
        throw std::runtime_error("Native object does not have the expected vtable");
    }
    for (const X86VtableEntry& entry : Entries) {
        if (entry.Offset > info.SizeOfImage - Rva || sizeof(std::uint32_t) > info.SizeOfImage - Rva - entry.Offset ||
            entry.Rva >= info.SizeOfImage) {
            throw std::runtime_error("Vtable method or slot exceeds main image bounds");
        }
        const std::uintptr_t slot = base + Rva + entry.Offset;
        RequireImageRange(slot, sizeof(std::uint32_t), module, PAGE_READONLY);
        RequireImageRange(base + entry.Rva, 1, module, PAGE_EXECUTE_READ);
        std::uint32_t method = 0;
        copied = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(slot), &method, sizeof(method), &copied) ||
            copied != sizeof(method) || method != base + entry.Rva) {
            throw std::runtime_error("Vtable method differs from approved main-image target");
        }
    }
}
void X86VtableBinding::RequireImageRange(std::uintptr_t address, std::size_t bytes, void* module, unsigned long protection) {
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query vtable image storage");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module || region.Protect != protection ||
        address < regionBase || address - regionBase >= region.RegionSize || bytes > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Vtable storage does not have the required main-image protection");
    }
}
std::vector<std::byte> X86VtableBinding::Capture(void* object, std::size_t byteSize) const {
    if (!object || byteSize < 4 || byteSize > 65536) { throw std::invalid_argument("Typed object capture requires a bounded complete native object"); }
    MEMORY_BASIC_INFORMATION region{};
    if (VirtualQuery(object,&region,sizeof(region)) != sizeof(region) || region.State != MEM_COMMIT ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY)) {
        throw std::runtime_error("Typed object is not ordinary readable data");
    }
    const auto address = reinterpret_cast<std::uintptr_t>(object);
    const auto base = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (address < base || address-base >= region.RegionSize || byteSize > region.RegionSize-(address-base)) {
        throw std::runtime_error("Typed object exceeds its complete readable region");
    }
    Require(object);
    std::vector<std::byte> bytes(byteSize);
    SIZE_T received = 0;
    if (!ReadProcessMemory(GetCurrentProcess(),object,bytes.data(),bytes.size(),&received) || received != bytes.size()) {
        throw std::runtime_error("Typed object capture was incomplete");
    }
    Require(bytes.data());
    Require(object);
    return bytes;
}
}
