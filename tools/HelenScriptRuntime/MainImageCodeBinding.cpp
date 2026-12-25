#include "MainImageCodeBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace helen::script {
MainImageCodeBinding::MainImageCodeBinding(std::uint32_t rva, std::vector<unsigned char> expected)
    : Rva(rva), Expected(std::move(expected)) {}
MainImageCodeBinding MainImageCodeBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Code binding exceeds its document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Code binding is not valid JSON"); }
    return Parse(*root);
}
MainImageCodeBinding MainImageCodeBinding::Parse(const JsonValue& value) {
    LiveProfileReader::Object(value, 2);
    const auto rva = static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "rva", 1, 4294967295.0));
    const std::string bytes = LiveProfileReader::Text(value, "expectedBytes");
    if (bytes.size() > 128 || bytes.size() % 2 != 0) { throw std::invalid_argument("Code binding requires one to 64 whole expected bytes"); }
    std::vector<unsigned char> expected;
    expected.reserve(bytes.size() / 2);
    for (std::size_t index = 0; index < bytes.size(); index += 2) {
        expected.push_back(static_cast<unsigned char>((Nibble(bytes[index]) << 4) | Nibble(bytes[index + 1])));
    }
    return MainImageCodeBinding(rva, std::move(expected));
}
std::uintptr_t MainImageCodeBinding::Resolve() const {
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info;
    if (!module || !GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info))) {
        throw std::system_error(GetLastError(), std::system_category(), "Query main image code binding");
    }
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
    if (base != reinterpret_cast<std::uintptr_t>(module) || Rva >= info.SizeOfImage ||
        Expected.size() > info.SizeOfImage - Rva || info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max() - base) {
        throw std::runtime_error("Code binding exceeds the actual main image extent");
    }
    const std::uintptr_t address = base + Rva;
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &region, sizeof(region)) != sizeof(region)) {
        throw std::system_error(GetLastError(), std::system_category(), "Query code binding memory protection");
    }
    const std::uintptr_t regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module ||
        region.Protect != PAGE_EXECUTE_READ || address < regionBase || address - regionBase >= region.RegionSize ||
        Expected.size() > region.RegionSize - (address - regionBase)) {
        throw std::runtime_error("Code binding is not wholly read/execute storage in the main image");
    }
    std::array<unsigned char, 64> actual;
    SIZE_T copied = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), actual.data(), Expected.size(), &copied) || copied != Expected.size()) {
        throw std::runtime_error("Code binding could not capture its complete expected range");
    }
    if (!std::equal(Expected.begin(), Expected.end(), actual.begin())) {
        throw std::runtime_error("Loaded main-image code differs from the approved expected bytes");
    }
    return address;
}
unsigned char MainImageCodeBinding::Nibble(char value) {
    if (value >= '0' && value <= '9') { return static_cast<unsigned char>(value - '0'); }
    if (value >= 'A' && value <= 'F') { return static_cast<unsigned char>(value - 'A' + 10); }
    if (value >= 'a' && value <= 'f') { return static_cast<unsigned char>(value - 'a' + 10); }
    throw std::invalid_argument("Code binding expected bytes contain a non-hexadecimal character");
}
}
