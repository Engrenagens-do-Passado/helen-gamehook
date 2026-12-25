#include <HelenHook/X86ExternalInterfaceDefinition.h>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
/** @brief Requires an actual finite integral JSON number within the caller's native bound without coercion. */
std::uint32_t ReadUnsigned(const helen::JsonValue& value, std::string_view name, std::uint32_t maximum) {
    const helen::JsonValue* member = value.FindMember(name);
    const std::optional<double> number = member ? member->AsNumber() : std::nullopt;
    if (!number || !std::isfinite(*number) || *number < 0 || *number > maximum || std::trunc(*number) != *number) {
        throw std::invalid_argument("External interface requires a bounded unsigned integer: " + std::string(name));
    }
    return static_cast<std::uint32_t>(*number);
}
/** @brief Requires the complete numeric record schema and delegates memory extent/tag validation to the shared codec layout. */
helen::PrimitiveRecordLayout ReadLayout(const helen::JsonValue& value, std::string_view name) {
    const helen::JsonValue* member = value.FindMember(name);
    if (!member || !member->AsObject() || member->AsObject()->size() != 6) {
        throw std::invalid_argument("External interface requires an exact numeric record layout");
    }
    return helen::PrimitiveRecordLayout(ReadUnsigned(*member, "recordSize", 256),
        ReadUnsigned(*member, "tagOffset", 255), ReadUnsigned(*member, "tagWidth", 4),
        ReadUnsigned(*member, "numberOffset", 255),
        ReadUnsigned(*member, "numberTag", std::numeric_limits<std::uint32_t>::max()),
        ReadUnsigned(*member, "undefinedTag", std::numeric_limits<std::uint32_t>::max()));
}
/** @brief Compares all record fields, including empty-tag ownership rules, without padding-sensitive memory comparisons. */
bool EqualLayout(const helen::PrimitiveRecordLayout& left, const helen::PrimitiveRecordLayout& right) noexcept {
    return left.RecordSize == right.RecordSize && left.TagOffset == right.TagOffset &&
        left.TagWidth == right.TagWidth && left.NumberOffset == right.NumberOffset &&
        left.NumberTag == right.NumberTag && left.UndefinedTag == right.UndefinedTag;
}
}

namespace helen {
X86ExternalInterfaceDefinition::X86ExternalInterfaceDefinition(std::string id, PrimitiveRecordLayout arguments,
    PrimitiveRecordLayout result, std::size_t resultOffset, std::size_t originalMethodIndex)
    : Id(std::move(id)), Arguments(arguments), Result(result), ResultOffset(resultOffset), OriginalMethodIndex(originalMethodIndex) {}

std::shared_ptr<const X86ExternalInterfaceDefinition> X86ExternalInterfaceDefinition::Parse(const JsonValue& value) {
    const JsonValue* idValue = value.FindMember("id");
    const JsonValue* kindValue = value.FindMember("kind");
    const std::string* id = idValue ? idValue->AsString() : nullptr;
    const std::string* kind = kindValue ? kindValue->AsString() : nullptr;
    if (!value.AsObject() || value.AsObject()->size() != 6 || !id || id->empty() || id->size() > 128 ||
        id->front() == '.' || id->find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos ||
        !kind || *kind != "x86-vtable") {
        throw std::invalid_argument("Unsupported or malformed external interface descriptor");
    }
    return std::shared_ptr<const X86ExternalInterfaceDefinition>(new X86ExternalInterfaceDefinition(*id,
        ReadLayout(value, "arguments"), ReadLayout(value, "result"),
        ReadUnsigned(value, "resultOffset", 65535), ReadUnsigned(value, "originalMethodIndex", 63)));
}

bool X86ExternalInterfaceDefinition::IsEquivalent(const X86ExternalInterfaceDefinition& other) const noexcept {
    return Id == other.Id && ResultOffset == other.ResultOffset && OriginalMethodIndex == other.OriginalMethodIndex &&
        EqualLayout(Arguments, other.Arguments) && EqualLayout(Result, other.Result);
}
}
