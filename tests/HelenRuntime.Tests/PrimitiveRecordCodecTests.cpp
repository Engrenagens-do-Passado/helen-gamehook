#include <HelenHook/PrimitiveRecordCodec.h>
#include <array>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <windows.h>

namespace {
/** @brief Exercises native numeric record layouts with independently constructed bytes rather than codec round trips. */
class PrimitiveRecordCodecTests final {
public:
    /** @brief Fails without assertion dialogs when a native layout or publication invariant differs. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Verifies a 16-byte argument record with a dword tag and an unaligned double field. */
    static void Read() {
        const helen::PrimitiveRecordLayout layout(16, 0, 4, 8, 3, 0);
        std::array<std::byte, 17> storage{};
        const std::uint32_t tag = 3;
        for (const double expected : {0.0, -2.5, 1.5, 4294967295.0}) {
            std::memcpy(storage.data() + 1, &tag, 4);
            std::memcpy(storage.data() + 9, &expected, 8);
            const auto before = storage;
            const auto record = std::span<const std::byte>(storage).subspan(1);
            Require(helen::PrimitiveRecordCodec::ReadNumber(record, layout) == expected, "Numeric argument decoded with wrong tag, alignment or payload offset");
            Require(storage == before, "Numeric read modified borrowed storage");
        }
        Require(!helen::PrimitiveRecordCodec::ReadNumber(std::span<const std::byte>(storage).first(15), layout), "Short record was read");
        for (const std::uint32_t wrong : {0u, 2u, 0x103u}) {
            std::memcpy(storage.data() + 1, &wrong, 4);
            Require(!helen::PrimitiveRecordCodec::ReadNumber(std::span<const std::byte>(storage).subspan(1), layout), "Wrong-width tag was coerced to numeric");
        }
    }
    /** @brief Verifies independently specified return bytes and preservation of padding in a different layout. */
    static void Write() {
        const helen::PrimitiveRecordLayout layout(24, 2, 1, 7, 9, 0);
        std::array<std::byte, 24> record;
        record.fill(std::byte{0xA5});
        record[2] = std::byte{0};
        auto expected = record;
        const double value = -1.5;
        expected[2] = std::byte{9};
        std::memcpy(expected.data() + 7, &value, 8);
        Require(helen::PrimitiveRecordCodec::WriteNumber(record, layout, value) && record == expected,
            "Numeric publication changed opaque bytes or used a fixed layout");
        Require(helen::PrimitiveRecordCodec::ReadNumber(record, layout) == value, "Alternate-layout numeric read failed");
        record[2] = std::byte{4};
        const auto managed = record;
        Require(!helen::PrimitiveRecordCodec::WriteNumber(record, layout, 1) && record == managed,
            "Numeric publication overwrote a managed/unknown value tag");
        record[2] = std::byte{0};
        const auto before = record;
        for (const double invalid : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
            Require(!helen::PrimitiveRecordCodec::WriteNumber(record, layout, invalid) && record == before,
                "Nonfinite publication changed borrowed record");
            record[2] = std::byte{9};
            std::memcpy(record.data() + 7, &invalid, 8);
            Require(!helen::PrimitiveRecordCodec::ReadNumber(record, layout), "Nonfinite record was accepted");
            record = before;
        }
    }
    /** @brief Exercises layout arithmetic before any buffer is accessed, including malicious maximum-size offsets. */
    static void Layouts() {
        const std::array<std::array<std::size_t, 4>, 8> invalid{{
            {0, 0, 1, 0}, {257, 0, 4, 8}, {16, 0, 3, 8}, {16, 0, 0, 8},
            {16, 0, 4, 2}, {16, 14, 4, 0}, {16, 0, 4, std::numeric_limits<std::size_t>::max()},
            {16, std::numeric_limits<std::size_t>::max(), 4, 0}}};
        for (const auto& fields : invalid) {
            bool rejected = false;
            try { (void)helen::PrimitiveRecordLayout(fields[0], fields[1], fields[2], fields[3], 3, 0); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Unsafe numeric layout was admitted");
        }
        for (const std::uint32_t numeric : {0u, 256u}) {
            bool rejected = false;
            try { (void)helen::PrimitiveRecordLayout(16, 0, 1, 8, numeric, 0); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Aliased or out-of-width tag was admitted");
        }
        const helen::PrimitiveRecordLayout wordTag(16, 12, 2, 0, 0x1234, 0);
        std::array<std::byte, 16> bytes{};
        const double expected = 7.25;
        std::memcpy(bytes.data(), &expected, 8);
        bytes[12] = std::byte{0x34}; bytes[13] = std::byte{0x12};
        Require(helen::PrimitiveRecordCodec::ReadNumber(bytes, wordTag) == expected, "Word tag or reversed field order failed");
        const auto before = bytes;
        Require(!helen::PrimitiveRecordCodec::WriteNumber(std::span<std::byte>(bytes).first(15), wordTag, 1) && bytes == before,
            "Short output buffer was mutated");
    }
};
}
/** @brief Runs architecture-neutral byte-layout tests with Windows crash dialogs disabled. */
int main() {
    SetErrorMode(0x8003);
    try { PrimitiveRecordCodecTests::Read(); PrimitiveRecordCodecTests::Write(); PrimitiveRecordCodecTests::Layouts(); std::cout << "PRIMITIVE_RECORD_CODEC_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
