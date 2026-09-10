#include "BridgeCodec.h"
#include <stdexcept>
#include <algorithm>
namespace {
    /** @brief Reads a checked fixed-width little-endian value without alignment assumptions. */
    std::uint64_t Read(std::span<const std::byte> bytes, std::size_t offset, std::size_t size) {
        std::uint64_t result=0;
        for (std::size_t index=0; index<size; ++index) { result |= std::uint64_t(std::to_integer<unsigned char>(bytes[offset+index])) << (8*index); }
        return result;
    }
    /** @brief Writes a scalar into an already allocated bounded output frame. */
    void Write(std::vector<std::byte>& bytes, std::size_t offset, std::size_t size, std::uint64_t value) {
        for (std::size_t index=0; index<size; ++index) { bytes[offset+index]=static_cast<std::byte>((value >> (8*index)) & 255); }
    }
    /** @brief Enforces message semantics for both decoded and locally constructed frames. */
    void Validate(const helen::sandbox::BridgeMessage& message) {
        using helen::sandbox::BridgeOperation;
        if (message.Version != 1 || message.RequestId == 0 ||
            std::all_of(message.SessionId.begin(),message.SessionId.end(),[](std::byte value) { return value==std::byte{0}; }) ||
            (message.Operation != BridgeOperation::ReadSnapshot && message.Operation != BridgeOperation::Snapshot) ||
            (message.Operation == BridgeOperation::ReadSnapshot && message.Value != 0) ||
            (message.Operation == BridgeOperation::Snapshot && message.Value != 42)) {
            throw std::invalid_argument("Invalid bridge message semantics");
        }
    }
}
namespace helen::sandbox {
    BridgeMessage BridgeCodec::Decode(std::span<const std::byte> wire) {
        if (wire.size()!=WireSize || Read(wire,0,4)!=0x48484B31 || Read(wire,8,4)!=WireSize) { throw std::invalid_argument("Invalid bridge frame"); }
        std::array<std::byte,16> session;
        std::copy_n(wire.begin()+20,16,session.begin());
        BridgeMessage result{static_cast<std::uint16_t>(Read(wire,4,2)),static_cast<BridgeOperation>(Read(wire,6,2)),Read(wire,12,8),session,static_cast<std::uint32_t>(Read(wire,36,4))};
        Validate(result);
        return result;
    }
    std::vector<std::byte> BridgeCodec::Encode(const BridgeMessage& message) {
        Validate(message);
        std::vector<std::byte> result(WireSize);
        Write(result,0,4,0x48484B31); Write(result,4,2,message.Version); Write(result,6,2,static_cast<std::uint16_t>(message.Operation));
        Write(result,8,4,WireSize); Write(result,12,8,message.RequestId); Write(result,36,4,message.Value);
        std::copy(message.SessionId.begin(),message.SessionId.end(),result.begin()+20);
        return result;
    }
}
