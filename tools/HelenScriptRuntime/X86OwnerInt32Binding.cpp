#include "X86OwnerInt32Binding.h"
#include "LiveProfileReader.h"
#include "WritableData.h"
#include <HelenHook/JsonParser.h>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86OwnerInt32Binding X86OwnerInt32Binding::Parse(std::string_view json, MainImageThreadBinding engineThread) {
    if (json.empty() || json.size() > 8192) { throw std::invalid_argument("Owner integer document exceeds its bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Owner integer document is invalid JSON"); }
    LiveProfileReader::Object(*root,5);
    return X86OwnerInt32Binding(*root,std::move(engineThread));
}
X86OwnerInt32Binding::X86OwnerInt32Binding(const JsonValue& root, MainImageThreadBinding engineThread)
    : EngineThread(std::move(engineThread)), Owner(X86MainImagePointerBinding::Parse(LiveProfileReader::Member(root,"owner"))),
      Evidence(MainImageCodeBinding::Parse(LiveProfileReader::Member(root,"evidence"))),
      Offset(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"offset",0,65532))),
      Minimum(static_cast<std::int32_t>(LiveProfileReader::Integer(root,"minimum",-2147483648.0,2147483647))),
      Maximum(static_cast<std::int32_t>(LiveProfileReader::Integer(root,"maximum",-2147483648.0,2147483647))) {
    if (Offset % 4 != 0 || Minimum > Maximum) { throw std::invalid_argument("Owner integer alignment or domain is invalid"); }
}
std::int32_t X86OwnerInt32Binding::RequireValue(double value) const {
    if (!std::isfinite(value) || std::trunc(value) != value || value < Minimum || value > Maximum) {
        throw std::invalid_argument("Owner integer value is outside its declared domain");
    }
    return static_cast<std::int32_t>(value);
}
volatile LONG* X86OwnerInt32Binding::RequireField(void* object, bool writable) const {
    const auto base = reinterpret_cast<std::uintptr_t>(object);
    if (base > std::numeric_limits<std::uintptr_t>::max() - Offset) { throw std::runtime_error("Owner integer address overflows"); }
    const auto address = base + Offset;
    MEMORY_BASIC_INFORMATION region{};
    if (address % alignof(LONG) != 0 || VirtualQuery(reinterpret_cast<const void*>(address),&region,sizeof(region)) != sizeof(region) ||
        region.State != MEM_COMMIT || (writable ? !IsWritableData(region) :
            (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY))) {
        throw std::runtime_error("Owner integer is not aligned ordinary data with required access");
    }
    const auto regionBase = reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    if (address < regionBase || address-regionBase > region.RegionSize || sizeof(LONG) > region.RegionSize-(address-regionBase)) {
        throw std::runtime_error("Owner integer exceeds its readable region");
    }
    return reinterpret_cast<volatile LONG*>(address);
}
OwnerInt32Snapshot X86OwnerInt32Binding::Capture() const {
    EngineThread.Require();
    (void)Evidence.Resolve();
    void* const object = Owner.Capture();
    const volatile LONG* const field = RequireField(object,false);
    LONG value;
    SIZE_T received = 0;
    if (!ReadProcessMemory(GetCurrentProcess(),const_cast<const LONG*>(field),&value,sizeof(value),&received) || received != sizeof(value)) {
        throw std::runtime_error("Owner integer capture failed");
    }
    Owner.RequireSame(object);
    EngineThread.Require();
    return OwnerInt32Snapshot(*this,object,RequireValue(value));
}
void X86OwnerInt32Binding::Apply(const OwnerInt32Snapshot& expected, double selected) const {
    if (&expected.Binding != this) { throw std::invalid_argument("Owner integer snapshot belongs to another binding"); }
    const LONG value = RequireValue(selected);
    (void)RequireValue(expected.Value);
    EngineThread.Require();
    (void)Evidence.Resolve();
    Owner.RequireSame(expected.Object);
    volatile LONG* const field = RequireField(expected.Object,true);
    if (InterlockedCompareExchange(field,value,expected.Value) != expected.Value) {
        throw std::runtime_error("Owner integer changed before conditional update");
    }
    Verify(expected,value);
}
void X86OwnerInt32Binding::Verify(const OwnerInt32Snapshot& expected, double selected) const {
    if (&expected.Binding != this) { throw std::invalid_argument("Owner integer snapshot belongs to another binding"); }
    const std::int32_t value = RequireValue(selected);
    const OwnerInt32Snapshot current = Capture();
    if (current.Object != expected.Object || current.Value != value) {
        throw std::runtime_error("Owner integer readback or object identity differs from the expected state");
    }
}
void X86OwnerInt32Binding::RequireReady(const OwnerInt32Snapshot& expected, double selected) const {
    if (&expected.Binding != this) { throw std::invalid_argument("Owner integer snapshot belongs to another binding"); }
    (void)RequireValue(selected);
    const OwnerInt32Snapshot current = Capture();
    if (current.Object != expected.Object || current.Value != expected.Value) {
        throw std::runtime_error("Owner integer snapshot is stale before staging");
    }
    (void)RequireField(current.Object,true);
    Owner.RequireSame(current.Object);
    EngineThread.Require();
}
}
