#include "LiveProfileReader.h"
#include <cmath>
#include <cctype>
#include <stdexcept>

namespace helen::script {
void LiveProfileReader::Object(const JsonValue& value, std::size_t count) {
    if (!value.IsObject() || value.AsObject()->size() != count) { throw std::invalid_argument("Live approval object does not match its exact schema"); }
}
const JsonValue& LiveProfileReader::Member(const JsonValue& value, std::string_view name) {
    const JsonValue* member = value.FindMember(name);
    if (!member) { throw std::invalid_argument("Live approval is missing required member: " + std::string(name)); }
    return *member;
}
std::string LiveProfileReader::Text(const JsonValue& value, std::string_view name) {
    const std::string* text = Member(value, name).AsString();
    if (!text || text->empty() || text->size() > 512) { throw std::invalid_argument("Live approval requires bounded nonempty text"); }
    for (const unsigned char character : *text) {
        if (character < 32 || character > 126) { throw std::invalid_argument("Live approval text must be printable ASCII"); }
    }
    return *text;
}
std::string LiveProfileReader::Identifier(const JsonValue& value, std::string_view name) {
    const std::string text = Text(value, name);
    if (text.size() > 128 || text.front() == '.' ||
        text.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Live approval identifier is invalid");
    }
    return text;
}
double LiveProfileReader::Number(const JsonValue& value, std::string_view name) {
    const auto number = Member(value, name).AsNumber();
    if (!number || !std::isfinite(*number)) { throw std::invalid_argument("Live approval requires a finite number"); }
    return *number;
}
double LiveProfileReader::Integer(const JsonValue& value, std::string_view name, double minimum, double maximum) {
    const double number = Number(value, name);
    if (number < minimum || number > maximum || std::trunc(number) != number) { throw std::invalid_argument("Live approval integer is outside its permitted range"); }
    return number;
}
const JsonValue::Array& LiveProfileReader::Array(const JsonValue& value, std::string_view name, std::size_t maximum) {
    const auto* array = Member(value, name).AsArray();
    if (!array || array->size() > maximum) { throw std::invalid_argument("Live approval array is invalid or exceeds its bound"); }
    return *array;
}
std::vector<LiveNumberConstraint> LiveProfileReader::Constraints(const JsonValue& value, std::string_view name) {
    std::vector<LiveNumberConstraint> constraints;
    for (const JsonValue& entry : Array(value, name, 64)) {
        Object(entry, 3);
        const auto integer = Member(entry, "integerOnly").AsBoolean();
        if (!integer) { throw std::invalid_argument("Live numeric kind must be an explicit Boolean"); }
        constraints.emplace_back(Number(entry, "minimum"), Number(entry, "maximum"), *integer);
    }
    return constraints;
}
void LiveProfileReader::RelativePath(std::string_view path) {
    if (path.empty() || path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/") != std::string_view::npos) {
        throw std::invalid_argument("Live asset path has unsupported characters");
    }
    std::size_t offset = 0;
    while (offset < path.size()) {
        const std::size_t end = path.find('/', offset);
        const std::string_view component = path.substr(offset, end == std::string_view::npos ? path.size() - offset : end - offset);
        if (component.empty() || component == "." || component == ".." || component.back() == '.') {
            throw std::invalid_argument("Live asset path is not normalized relative content");
        }
        std::string stem(component.substr(0, component.find('.')));
        for (char& character : stem) { character = static_cast<char>(std::toupper(static_cast<unsigned char>(character))); }
        if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
            (stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) && stem[3] >= '1' && stem[3] <= '9')) {
            throw std::invalid_argument("Live asset cannot name a Windows device");
        }
        if (end == std::string_view::npos) { return; }
        offset = end + 1;
    }
    throw std::invalid_argument("Live asset path cannot end in a separator");
}
}
