#include "X86CountedWideStringBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace helen::script {
X86CountedWideStringBinding::X86CountedWideStringBinding(X86MainImagePointerBinding owner, X86VtableBinding vtable, std::uint32_t dataOffset, std::uint32_t maximumCount)
    : Owner(std::move(owner)), Vtable(std::move(vtable)), DataOffset(dataOffset), MaximumCount(maximumCount) {}
X86CountedWideStringBinding X86CountedWideStringBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Counted string binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Counted string binding requires valid JSON"); }
    LiveProfileReader::Object(*root, 4);
    const auto offset = static_cast<std::uint32_t>(LiveProfileReader::Integer(*root, "dataOffset", 4, 4096));
    if (offset % 4 != 0) { throw std::invalid_argument("Counted string header must be aligned"); }
    const auto maximum = static_cast<std::uint32_t>(LiveProfileReader::Integer(*root, "maximumCount", 2, 32768));
    return X86CountedWideStringBinding(X86MainImagePointerBinding::Parse(LiveProfileReader::Member(*root, "owner")),
        X86VtableBinding::Parse(LiveProfileReader::Member(*root, "vtable")), offset, maximum);
}
std::wstring X86CountedWideStringBinding::Capture() const {
    static_assert(sizeof(wchar_t) == 2, "Counted strings require UTF-16 code units");
    void* const owner = Owner.Capture();
    Vtable.Require(owner);
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(owner);
    if (DataOffset > std::numeric_limits<std::uintptr_t>::max() - base) { throw std::runtime_error("Counted string header address overflows"); }
    const std::uintptr_t address = base + DataOffset;
    std::array<std::uint32_t, 3> header;
    ReadData(address, header.data(), sizeof(header));
    if (header[0] == 0 || header[1] < 2 || header[1] > MaximumCount || header[2] < header[1] || header[2] > 2147483647U) {
        throw std::runtime_error("Counted string pointer/count/capacity is invalid");
    }
    std::vector<wchar_t> buffer(header[1]);
    ReadData(header[0], buffer.data(), buffer.size() * sizeof(wchar_t));
    if (buffer.back() != 0 || std::find(buffer.begin(), buffer.end() - 1, L'\0') != buffer.end() - 1) {
        throw std::runtime_error("Counted string has missing or premature termination");
    }
    Owner.RequireSame(owner);
    std::array<std::uint32_t, 3> after;
    ReadData(address, after.data(), sizeof(after));
    if (after != header) { throw std::runtime_error("Counted string header changed during capture"); }
    Vtable.Require(owner);
    return std::wstring(buffer.begin(), buffer.end() - 1);
}
void X86CountedWideStringBinding::ReadData(std::uintptr_t address, void* output, std::size_t bytes) {
    if (address == 0 || bytes == 0 || bytes > 65536 || bytes > std::numeric_limits<std::uintptr_t>::max() - address) {
        throw std::runtime_error("Counted string read exceeds its native bounds");
    }
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query counted string storage");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY) ||
        address < regionBase || address - regionBase >= region.RegionSize || bytes > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Counted string range is not wholly readable data");
    }
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), output, bytes, &copied) || copied != bytes) {
        throw std::runtime_error("Counted string range could not be captured completely");
    }
}
}
