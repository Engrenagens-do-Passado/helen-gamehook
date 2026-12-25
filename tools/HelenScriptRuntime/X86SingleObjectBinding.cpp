#include "X86SingleObjectBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86SingleObjectBinding X86SingleObjectBinding::Parse(std::string_view json, MainImageThreadBinding engineThread) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Single-object document exceeds its bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Single-object document is invalid JSON"); }
    LiveProfileReader::Object(*root,2);
    const auto data = static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"dataRva",1,4294967295.0));
    const auto count = static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"countRva",1,4294967295.0));
    if (data == count || data % 4 != 0 || count % 4 != 0) { throw std::invalid_argument("Single-object slots must be distinct aligned DWORDs"); }
    return X86SingleObjectBinding(data,count,std::move(engineThread));
}
X86SingleObjectBinding::X86SingleObjectBinding(std::uint32_t dataRva, std::uint32_t countRva, MainImageThreadBinding engineThread)
    : Data(X86MainImagePointerBinding::Parse("{\"rva\":" + std::to_string(dataRva) + "}")),
      Count(MainImagePayloadBinding::Parse("{\"rva\":" + std::to_string(countRva) + "}",
          Int32PayloadLayout::Parse(R"({"byteSize":4,"fields":[{"id":0,"offset":0,"writable":false}]})"), std::move(engineThread))) {}
void X86SingleObjectBinding::RequireSingle() const {
    if (Count.Layout.Read(Count.Capture(),0) != 1) { throw std::runtime_error("Native operation requires exactly one object"); }
}
void* X86SingleObjectBinding::ReadElement(void* data) {
    MEMORY_BASIC_INFORMATION region{};
    const auto address = reinterpret_cast<std::uintptr_t>(data);
    if (VirtualQuery(data,&region,sizeof(region)) != sizeof(region) || region.State != MEM_COMMIT ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY)) {
        throw std::runtime_error("Single-object array storage is not ordinary readable data");
    }
    const auto base = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (address < base || address-base >= region.RegionSize || sizeof(std::uint32_t) > region.RegionSize-(address-base)) {
        throw std::runtime_error("Single-object pointer exceeds readable array storage");
    }
    std::uint32_t value;
    SIZE_T received = 0;
    if (!ReadProcessMemory(GetCurrentProcess(),data,&value,sizeof(value),&received) || received != sizeof(value) || value == 0) {
        throw std::runtime_error("Single-object pointer is missing or unreadable");
    }
    void* const object = reinterpret_cast<void*>(static_cast<std::uintptr_t>(value));
    if (VirtualQuery(object,&region,sizeof(region)) != sizeof(region) || region.State != MEM_COMMIT ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY)) {
        throw std::runtime_error("Single object does not begin in ordinary readable data");
    }
    return object;
}
void* X86SingleObjectBinding::Capture() const {
    RequireSingle();
    void* const data = Data.Capture();
    void* const object = ReadElement(data);
    Data.RequireSame(data);
    RequireSingle();
    if (ReadElement(data) != object) { throw std::runtime_error("Single-object identity changed during capture"); }
    Data.RequireSame(data);
    RequireSingle();
    return object;
}
void X86SingleObjectBinding::RequireSame(void* expected) const {
    if (!expected) { throw std::invalid_argument("Single-object baseline must be present"); }
    if (Capture() != expected) { throw std::runtime_error("Single-object owner changed from the required baseline"); }
}
}
