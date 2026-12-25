#include "Int32PayloadLayout.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <bit>
#include <cstring>
#include <utility>

namespace helen::script {
Int32PayloadLayout::Int32PayloadLayout(std::size_t byteSize, std::vector<Int32PayloadField> fields)
    : Fields(std::move(fields)), ByteSize(byteSize) {
    static_assert(std::endian::native == std::endian::little);
    if (ByteSize < 4 || ByteSize > 65536 || Fields.empty() || Fields.size() > 64) { throw std::invalid_argument("Integer payload layout exceeds its bounds"); }
    for (std::size_t index = 0; index < Fields.size(); ++index) {
        const auto& field = Fields[index];
        if (field.Offset > ByteSize || sizeof(std::int32_t) > ByteSize - field.Offset) { throw std::invalid_argument("Integer payload field exceeds captured extent"); }
        for (std::size_t prior = 0; prior < index; ++prior) {
            const auto& other = Fields[prior];
            if (field.Id == other.Id || (field.Offset < other.Offset + 4 && other.Offset < field.Offset + 4)) {
                throw std::invalid_argument("Integer payload fields overlap or repeat identity");
            }
        }
    }
}
Int32PayloadLayout Int32PayloadLayout::Parse(std::string_view json) {
    if (json.empty() || json.size() > 32768) { throw std::invalid_argument("Integer payload layout document exceeds its bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Integer payload layout is not valid JSON"); }
    LiveProfileReader::Object(*root, 2);
    const std::size_t byteSize = static_cast<std::size_t>(LiveProfileReader::Integer(*root, "byteSize", 4, 65536));
    std::vector<Int32PayloadField> fields;
    for (const auto& field : LiveProfileReader::Array(*root, "fields", 64)) {
        LiveProfileReader::Object(field, 3);
        const auto writable = LiveProfileReader::Member(field, "writable").AsBoolean();
        if (!writable) { throw std::invalid_argument("Integer payload writable flag must be an explicit Boolean"); }
        fields.emplace_back(static_cast<std::uint32_t>(LiveProfileReader::Integer(field, "id", 0, 63)),
            static_cast<std::size_t>(LiveProfileReader::Integer(field, "offset", 0, 65532)), *writable);
    }
    return Int32PayloadLayout(byteSize, std::move(fields));
}
std::int32_t Int32PayloadLayout::Read(std::span<const std::byte> bytes, std::uint32_t field) const {
    RequireSize(bytes);
    const auto& selected = RequireField(field);
    std::int32_t value;
    std::memcpy(&value, bytes.data() + selected.Offset, sizeof(value));
    return value;
}
std::vector<std::byte> Int32PayloadLayout::Build(std::span<const std::byte> bytes, std::span<const Int32PayloadEdit> edits) const {
    RequireSize(bytes);
    if (edits.size() > Fields.size()) { throw std::invalid_argument("Integer payload edit count exceeds declared fields"); }
    std::uint64_t selected = 0;
    for (const auto& edit : edits) {
        const auto& field = RequireField(edit.Field);
        const std::uint64_t bit = std::uint64_t{1} << field.Id;
        if (!field.Writable || (selected & bit) != 0) { throw std::invalid_argument("Integer payload edit is readonly or duplicated"); }
        selected |= bit;
    }
    std::vector<std::byte> result(bytes.begin(), bytes.end());
    for (const auto& edit : edits) {
        const auto& field = RequireField(edit.Field);
        std::memcpy(result.data() + field.Offset, &edit.Value, sizeof(edit.Value));
    }
    return result;
}
std::vector<std::byte> Int32PayloadLayout::BuildSelected(std::span<const std::byte> bytes, std::span<const double> values,
    std::uint64_t selectedMask) const {
    RequireSize(bytes);
    if (values.empty() || values.size() > 64) { throw std::invalid_argument("Selected payload values require one to 64 entries"); }
    std::vector<Int32PayloadEdit> edits;
    for (std::uint32_t field = 0; field < 64; ++field) {
        if ((selectedMask & (std::uint64_t{1} << field)) == 0) { continue; }
        if (field >= values.size()) { throw std::invalid_argument("Selected payload field has no supplied value"); }
        edits.emplace_back(field, values[field]);
    }
    return Build(bytes, edits);
}
const Int32PayloadField& Int32PayloadLayout::RequireField(std::uint32_t id) const {
    for (const auto& field : Fields) { if (field.Id == id) { return field; } }
    throw std::invalid_argument("Integer payload field is not declared");
}
void Int32PayloadLayout::RequireSize(std::span<const std::byte> bytes) const {
    if (bytes.size() != ByteSize) { throw std::invalid_argument("Integer payload snapshot has the wrong byte size"); }
}
void Int32PayloadLayout::RequireSelectedValues(std::span<const std::byte> bytes, std::span<const double> values, std::uint64_t selectedMask) const {
    RequireSize(bytes);
    if (values.empty() || values.size() > 64) { throw std::invalid_argument("Readback expectations require one to 64 entries"); }
    std::vector<Int32PayloadEdit> expected;
    for (std::uint32_t field = 0; field < 64; ++field) {
        if ((selectedMask & (std::uint64_t{1} << field)) == 0) { continue; }
        if (field >= values.size()) { throw std::invalid_argument("Readback field has no supplied expectation"); }
        (void)RequireField(field);
        expected.emplace_back(field,values[field]);
    }
    for (const auto& field : expected) {
        if (Read(bytes,field.Field) != field.Value) { throw std::runtime_error("Native payload readback differs at field " + std::to_string(field.Field)); }
    }
}
}
