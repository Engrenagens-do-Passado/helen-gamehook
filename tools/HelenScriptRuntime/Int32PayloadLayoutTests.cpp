#include "Int32PayloadLayout.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Keeps contract assertions active in optimized test builds. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Requires malformed layout data to fail instead of widening native byte authority. */
void Reject(std::string_view json) {
    bool rejected = false;
    try { (void)helen::script::Int32PayloadLayout::Parse(json); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected, "Invalid payload layout accepted");
}
/** @brief Verifies byte-preserving read/build behavior using literals independent of any layout generator. */
void Run() {
    using namespace helen::script;
    const auto layout = Int32PayloadLayout::Parse(R"({"byteSize":16,"fields":[{"id":2,"offset":1,"writable":true},{"id":9,"offset":8,"writable":false}]})");
    const std::array<std::byte, 16> before{
        std::byte{0x5a}, std::byte{0xff}, std::byte{0xff}, std::byte{0xff}, std::byte{0x7f}, std::byte{0x5a}, std::byte{0x5a}, std::byte{0x5a},
        std::byte{0}, std::byte{0}, std::byte{0}, std::byte{0x80}, std::byte{0x5a}, std::byte{0x5a}, std::byte{0x5a}, std::byte{0x5a}};
    Require(layout.Read(before, 2) == 2147483647 && layout.Read(before, 9) == (-2147483647 - 1), "Signed or unaligned payload read changed");
    auto expected = before;
    expected[1] = std::byte{0xfe}; expected[2] = std::byte{0xff}; expected[3] = std::byte{0xff}; expected[4] = std::byte{0xff};
    const auto patched = layout.Build(before, std::array<Int32PayloadEdit, 1>{Int32PayloadEdit(2, -2)});
    Require(std::equal(patched.begin(), patched.end(), expected.begin(), expected.end()), "Build changed unrelated payload bytes");
    Require(layout.Read(before, 2) == 2147483647, "Build mutated original native snapshot");
    std::array<double,10> observedValues{};
    observedValues[2] = 2147483647;
    observedValues[9] = layout.Read(before,9);
    layout.RequireSelectedValues(before,observedValues,(std::uint64_t{1} << 2) | (std::uint64_t{1} << 9));
    observedValues[9] += 1;
    bool mirrorMismatch = false;
    try { layout.RequireSelectedValues(before,observedValues,std::uint64_t{1} << 9); }
    catch (const std::runtime_error&) { mirrorMismatch = true; }
    Require(mirrorMismatch,"Readonly field mismatch was accepted");
    for (std::uint64_t mask : {std::uint64_t{1},std::uint64_t{1} << 63}) {
        bool invalidSelection = false;
        try { layout.RequireSelectedValues(before,observedValues,mask); } catch (const std::invalid_argument&) { invalidSelection = true; }
        Require(invalidSelection,"Unknown or missing selected readback field was accepted");
    }
    std::array<double, 10> values{};
    values[2] = -2;
    Require(layout.BuildSelected(before, values, 4) == patched, "Selected values produced different bytes than explicit edits");
    Require(layout.BuildSelected(before, values, 0) == std::vector<std::byte>(before.begin(), before.end()), "No-op selected values changed bytes");
    for (std::uint64_t mask : {std::uint64_t{1},std::uint64_t{512},std::uint64_t{1024}}) {
        bool rejected = false;
        try { (void)layout.BuildSelected(before, values, mask); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Unknown, readonly or absent numeric field was selected");
    }
    for (double invalid : {0.5, 2147483648.0, std::numeric_limits<double>::infinity()}) {
        values[2] = invalid;
        bool rejected = false;
        try { (void)layout.BuildSelected(before, values, 4); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Selected numeric value bypassed integer validation");
    }
    for (std::size_t count : {std::size_t{0},std::size_t{2},std::size_t{65}}) {
        bool rejected = false;
        try { (void)layout.BuildSelected(before, std::vector<double>(count, 1), 4); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Invalid selected value span accepted");
    }
    for (const unsigned id : {0U, 9U}) {
        bool rejected = false;
        try { (void)layout.Build(before, std::array<Int32PayloadEdit, 1>{Int32PayloadEdit(id, 0)}); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Unknown or readonly field accepted a write");
    }
    bool duplicate = false;
    try { (void)layout.Build(before, std::array<Int32PayloadEdit, 2>{Int32PayloadEdit(2, 0), Int32PayloadEdit(2, 1)}); }
    catch (const std::invalid_argument&) { duplicate = true; }
    Require(duplicate, "Duplicate edit accepted");
    for (double value : {0.5, 2147483648.0, -2147483649.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try { (void)Int32PayloadEdit(2, value); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Invalid numeric edit narrowed into native storage");
    }
    bool wrongSize = false;
    try { (void)layout.Read(std::span(before).first(15), 2); } catch (const std::invalid_argument&) { wrongSize = true; }
    Require(wrongSize, "Truncated snapshot was accepted");
    const std::array<std::byte, 17> oversized{};
    bool oversizedRejected = false;
    try { (void)layout.Build(oversized, {}); } catch (const std::invalid_argument&) { oversizedRejected = true; }
    Require(oversizedRejected, "Oversized snapshot was accepted");
    const auto unchanged = layout.Build(before, {});
    Require(std::equal(unchanged.begin(), unchanged.end(), before.begin(), before.end()), "Empty edit changed captured bytes");
    const auto multiple = Int32PayloadLayout::Parse(R"({"byteSize":16,"fields":[{"id":0,"offset":1,"writable":true},{"id":63,"offset":12,"writable":true}]})");
    auto multipleExpected = before;
    multipleExpected[1] = std::byte{0}; multipleExpected[2] = std::byte{0}; multipleExpected[3] = std::byte{0}; multipleExpected[4] = std::byte{0x80};
    multipleExpected[12] = std::byte{0xff}; multipleExpected[13] = std::byte{0xff}; multipleExpected[14] = std::byte{0xff}; multipleExpected[15] = std::byte{0x7f};
    const auto multipleResult = multiple.Build(before, std::array<Int32PayloadEdit, 2>{Int32PayloadEdit(63, 2147483647), Int32PayloadEdit(0, -2147483648.0)});
    Require(std::equal(multipleResult.begin(), multipleResult.end(), multipleExpected.begin(), multipleExpected.end()), "Simultaneous boundary edits changed opaque bytes or lost a field");
    std::array<double, 64> boundaryValues{};
    boundaryValues[0] = -2147483648.0;
    boundaryValues[63] = 2147483647;
    Require(multiple.BuildSelected(before, boundaryValues, (std::uint64_t{1} << 63) | 1) == multipleResult,
        "Selected bit 63 or signed boundaries changed");
    for (const char* json : {
        R"({"byteSize":16,"fields":[]})",
        R"({"byteSize":3,"fields":[{"id":0,"offset":0,"writable":true}]})",
        R"({"byteSize":65537,"fields":[{"id":0,"offset":0,"writable":true}]})",
        R"({"byteSize":16,"fields":[{"id":64,"offset":0,"writable":true}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":13,"writable":true}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":0,"writable":1}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":0}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":0,"writable":true},{"id":0,"offset":4,"writable":true}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":0,"writable":true},{"id":1,"offset":3,"writable":true}]})",
        R"({"byteSize":16,"fields":[{"id":0,"offset":0.5,"writable":true}]})",
        R"({"byteSize":16,"extra":0,"fields":[{"id":0,"offset":0,"writable":true}]})"}) { Reject(json); }
}
}
/** @brief Exercises only native buffers and descriptors, never live game pointers. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "INT32_PAYLOAD_LAYOUT_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
