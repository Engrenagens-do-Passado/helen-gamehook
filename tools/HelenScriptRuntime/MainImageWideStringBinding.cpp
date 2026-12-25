#include "MainImageWideStringBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

namespace helen::script {
MainImageWideStringBinding::MainImageWideStringBinding(std::uint32_t rva, std::uint32_t capacity)
    : Rva(rva), Capacity(capacity), Owner(std::this_thread::get_id()) {}
MainImageWideStringBinding MainImageWideStringBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Wide string binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Wide string binding requires valid JSON"); }
    return Parse(*root);
}
MainImageWideStringBinding MainImageWideStringBinding::Parse(const JsonValue& value) {
    LiveProfileReader::Object(value, 2);
    return MainImageWideStringBinding(static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "rva", 1, 4294967295.0)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "capacity", 2, 32768)));
}
std::wstring MainImageWideStringBinding::Capture() const {
    static_assert(sizeof(wchar_t) == 2, "Native buffer requires UTF-16 code units");
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Wide string capture requires its owner thread"); }
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::runtime_error("Cannot query wide string main image");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(module);
    const std::size_t byteSize = static_cast<std::size_t>(Capacity) * sizeof(wchar_t);
    if (info.lpBaseOfDll != module || Rva >= info.SizeOfImage || byteSize > info.SizeOfImage - Rva ||
        info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Wide string buffer exceeds main image extent");
    }
    const std::uintptr_t address = base + Rva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::runtime_error("Cannot query wide string buffer memory");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY) ||
        address < regionBase || address - regionBase >= region.RegionSize || byteSize > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Wide string buffer is not wholly readable main-image data");
    }
    std::vector<wchar_t> buffer(Capacity);
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), buffer.data(), byteSize, &copied) || copied != byteSize) {
        throw std::runtime_error("Wide string buffer could not be captured completely");
    }
    const auto terminator = std::find(buffer.begin(), buffer.end(), L'\0');
    if (terminator == buffer.begin() || terminator == buffer.end()) {
        throw std::runtime_error("Required wide string is empty or unterminated");
    }
    return std::wstring(buffer.begin(), terminator);
}
}
