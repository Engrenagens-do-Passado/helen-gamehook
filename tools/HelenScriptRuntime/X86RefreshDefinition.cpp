#include "X86RefreshDefinition.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <psapi.h>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86RefreshDefinition X86RefreshDefinition::Parse(std::string_view json) {
    if (json.empty() || json.size() > 16384) { throw std::invalid_argument("Refresh declaration exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Refresh declaration requires valid JSON"); }
    LiveProfileReader::Object(*root,6);
    return X86RefreshDefinition(*root);
}
X86RefreshDefinition::X86RefreshDefinition(const JsonValue& root)
    : Site(MainImageCodeBinding::Parse(LiveProfileReader::Member(root,"site"))),
      SkipRva(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"skipRva",1,4294967295.0))),
      RebuildRva(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"rebuildRva",1,4294967295.0))),
      DeviceOffset(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"deviceOffset",4,65532))),
      ReturnRvas(ReadArray(root,"returnRvas",15)), FrameOffsets(ReadArray(root,"frameOffsets",16)) {
    if (DeviceOffset % 4 != 0) { throw std::invalid_argument("Refresh device field must be DWORD aligned"); }
    (void)X86ReturnChain(FrameOffsets,ReturnRvas);
    RequireBranch(LiveProfileReader::Member(root,"site"));
}
std::vector<std::uint32_t> X86RefreshDefinition::ReadArray(const JsonValue& root, std::string_view name, std::size_t maximum) {
    const auto& source = LiveProfileReader::Array(root,name,maximum);
    if (source.empty()) { throw std::invalid_argument("Refresh arrays cannot be empty"); }
    std::vector<std::uint32_t> values;
    for (const JsonValue& entry : source) {
        const auto value = entry.AsNumber();
        if (!value || !std::isfinite(*value) || std::trunc(*value) != *value || *value < 1 || *value > 4294967295.0) {
            throw std::invalid_argument("Refresh array requires positive exact DWORD integers");
        }
        values.push_back(static_cast<std::uint32_t>(*value));
    }
    return values;
}
void X86RefreshDefinition::RequireBranch(const JsonValue& site) const {
    static_assert(std::endian::native == std::endian::little);
    const std::string text = LiveProfileReader::Text(site,"expectedBytes");
    if (text.size() != 16) { throw std::invalid_argument("Refresh bridge requires exactly eight original instruction bytes"); }
    std::array<unsigned char,8> code{};
    for (std::size_t index = 0; index < code.size(); ++index) {
        unsigned value = 0;
        const char* const begin = text.data()+index*2;
        const auto result = std::from_chars(begin,begin+2,value,16);
        if (result.ec != std::errc{} || result.ptr != begin+2 || value > 255) { throw std::invalid_argument("Invalid refresh instruction bytes"); }
        code[index] = static_cast<unsigned char>(value);
    }
    if (code[0] != 0x85 || code[1] != 0xc0 || code[2] != 0x0f || code[3] != 0x84) {
        throw std::invalid_argument("Refresh bridge accepts only TEST EAX,EAX followed by near JE");
    }
    std::int32_t displacement = 0;
    std::memcpy(&displacement,code.data()+4,sizeof(displacement));
    const std::int64_t fallthrough = static_cast<std::int64_t>(Site.Rva)+8;
    const std::int64_t taken = fallthrough+displacement;
    if (fallthrough > 4294967295LL || taken < 1 || taken > 4294967295LL ||
        RebuildRva != fallthrough || SkipRva != taken || SkipRva == RebuildRva ||
        (SkipRva >= Site.Rva && SkipRva < fallthrough)) {
        throw std::invalid_argument("Refresh destinations differ from the original branch or overlap its splice");
    }
}
std::uintptr_t X86RefreshDefinition::ResolveExecutable(std::uint32_t rva) {
#if defined(_M_IX86)
    const HMODULE module = GetModuleHandleW(nullptr);
    MODULEINFO info{};
    if (!module || !GetModuleInformation(GetCurrentProcess(),module,&info,sizeof(info))) {
        throw std::runtime_error("Cannot query refresh main image");
    }
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    if (info.lpBaseOfDll != module || rva == 0 || rva >= info.SizeOfImage || info.SizeOfImage > std::numeric_limits<std::uintptr_t>::max()-base) {
        throw std::runtime_error("Refresh code identity exceeds the main image");
    }
    const auto address = base+rva;
    MEMORY_BASIC_INFORMATION region{};
    if (VirtualQuery(reinterpret_cast<const void*>(address),&region,sizeof(region)) != sizeof(region) ||
        region.State != MEM_COMMIT || region.Type != MEM_IMAGE || region.AllocationBase != module || region.Protect != PAGE_EXECUTE_READ) {
        throw std::runtime_error("Refresh destination is not approved main-image executable storage");
    }
    return address;
#else
    (void)rva;
    throw std::runtime_error("Native refresh destinations require an x86 host");
#endif
}
std::uintptr_t X86RefreshDefinition::ResolveSkip() const { return ResolveExecutable(SkipRva); }
std::uintptr_t X86RefreshDefinition::ResolveRebuild() const { return ResolveExecutable(RebuildRva); }
X86ReturnChain X86RefreshDefinition::ResolveReturnChain() const {
    std::vector<std::uint32_t> returns;
    for (std::uint32_t rva : ReturnRvas) { returns.push_back(static_cast<std::uint32_t>(ResolveExecutable(rva))); }
    return X86ReturnChain(FrameOffsets,std::move(returns));
}
}
