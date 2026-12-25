#include "X86ConfigCacheReader.h"
#include "ConfigPayloadField.h"
#include "Int32PayloadLayout.h"
#include "IniNumericBinding.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
ConfigCacheIdentity X86ConfigCacheReader::CaptureIdentity() const {
    if (std::this_thread::get_id()!=Owner) { throw std::logic_error("Cache identity capture requires its owner thread"); }
    EngineThread.Require();
    void* const object = CacheBinding.Capture();
    EngineThread.Require();
    return ConfigCacheIdentity(*this,object);
}
void X86ConfigCacheReader::RequireIdentity(const ConfigCacheIdentity& identity) const {
    if (&identity.Binding!=this) { throw std::invalid_argument("Cache identity belongs to another reader"); }
    if (std::this_thread::get_id()!=Owner) { throw std::logic_error("Cache identity verification requires its owner thread"); }
    EngineThread.Require();
    CacheBinding.RequireSame(identity.Object);
    EngineThread.Require();
}
X86ConfigCacheReader::X86ConfigCacheReader(MainImageCodeBinding booleanGetter, MainImageCodeBinding integerGetter,
    X86MainImagePointerBinding cacheBinding, MainImageThreadBinding engineThread)
    : BooleanGetter(std::move(booleanGetter)), IntegerGetter(std::move(integerGetter)), CacheBinding(std::move(cacheBinding)),
      EngineThread(std::move(engineThread)), Owner(std::this_thread::get_id()) {
#if !defined(_M_IX86)
    throw std::runtime_error("Config getter ABI requires an x86 host");
#endif
}
void X86ConfigCacheReader::RequireText(const std::wstring& text) {
    if (text.empty() || text.size() > 32767 || text.find(L'\0') != std::wstring::npos) {
        throw std::invalid_argument("Config getter requires bounded nonempty text without embedded NULs");
    }
}
std::int32_t X86ConfigCacheReader::Read(const std::wstring& section, const std::wstring& key,
    const std::wstring& filename, bool boolean) const {
#if defined(_M_IX86)
    const std::optional<std::int32_t> value = ReadAvailable(section, key, filename, boolean);
    if (!value) { throw std::runtime_error("Required engine config value is missing"); }
    return *value;
#else
    (void)section;
    (void)key;
    (void)filename;
    (void)boolean;
    throw std::runtime_error("Config getter ABI requires an x86 host");
#endif
}
std::optional<std::int32_t> X86ConfigCacheReader::ReadAvailable(const std::wstring& section, const std::wstring& key,
    const std::wstring& filename, bool boolean) const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Config getter requires its owner thread"); }
    RequireText(section);
    RequireText(key);
    RequireText(filename);
    const std::uintptr_t booleanEntry = BooleanGetter.Resolve();
    const std::uintptr_t integerEntry = IntegerGetter.Resolve();
    void* const cache = CacheBinding.Capture();
#if defined(_M_IX86)
    /** @brief Verified x86 callee receives ECX receiver and four stack arguments; return value indicates presence. */
    using Getter = int(__thiscall*)(void*, const wchar_t*, const wchar_t*, int*, const wchar_t*);
    int value = -1;
    const Getter getter = reinterpret_cast<Getter>(boolean ? booleanEntry : integerEntry);
    EngineThread.Require();
    const int present = getter(cache, section.c_str(), key.c_str(), &value, filename.c_str());
    EngineThread.Require();
    CacheBinding.RequireSame(cache);
    if (present == 0) { return std::nullopt; }
    if (boolean && value != 0 && value != 1) { throw std::runtime_error("Engine config Boolean is not zero or one"); }
    return value;
#else
    (void)booleanEntry;
    (void)integerEntry;
    (void)boolean;
    (void)cache;
    throw std::runtime_error("Config getter ABI requires an x86 host");
#endif
}
bool X86ConfigCacheReader::ReadBoolean(const std::wstring& section, const std::wstring& key,
    const std::wstring& filename) const {
    return Read(section, key, filename, true) == 1;
}
std::int32_t X86ConfigCacheReader::ReadInteger(const std::wstring& section, const std::wstring& key,
    const std::wstring& filename) const {
    return Read(section, key, filename, false);
}
std::int32_t X86ConfigCacheReader::ReadField(const IniNumericBinding& field, const std::wstring& filename) const {
    return Read(field.Section, field.Key, filename, field.GetFormat() == IniNumberFormat::Boolean);
}
std::optional<std::int32_t> X86ConfigCacheReader::ReadAvailableField(const IniNumericBinding& field,
    const std::wstring& filename) const {
    return ReadAvailable(field.Section, field.Key, filename, field.GetFormat() == IniNumberFormat::Boolean);
}
std::vector<std::int32_t> X86ConfigCacheReader::ReadFields(std::span<const IniNumericBinding> fields,
    const std::wstring& filename) const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Config capture requires its owner thread"); }
    if (fields.empty() || fields.size() > 31) { throw std::invalid_argument("Config capture requires one to 31 fields"); }
    RequireText(filename);
    void* const cache = CacheBinding.Capture();
    std::vector<std::int32_t> values;
    values.reserve(fields.size());
    for (const IniNumericBinding& field : fields) {
        values.push_back(ReadField(field, filename));
        CacheBinding.RequireSame(cache);
    }
    return values;
}
void X86ConfigCacheReader::RequirePayload(std::span<const ConfigPayloadField> fields, const Int32PayloadLayout& layout,
    std::span<const std::byte> payload, const std::wstring& filename) const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Config/payload validation requires its owner thread"); }
    if (fields.empty() || fields.size() > 31) { throw std::invalid_argument("Config/payload validation requires one to 31 fields"); }
    std::vector<IniNumericBinding> bindings;
    std::vector<std::int32_t> expected;
    std::uint64_t selected = 0;
    for (const ConfigPayloadField& field : fields) {
        const std::uint64_t bit = std::uint64_t{1} << field.PayloadField;
        if ((selected & bit) != 0) { throw std::invalid_argument("Config/payload validation repeats a field"); }
        selected |= bit;
        const std::int32_t value = layout.Read(payload, field.PayloadField);
        (void)field.Config.Encode(value);
        bindings.push_back(field.Config);
        expected.push_back(value);
    }
    if (ReadFields(bindings, filename) != expected) {
        throw std::runtime_error("Required engine cache values differ from the settings payload");
    }
}
}
