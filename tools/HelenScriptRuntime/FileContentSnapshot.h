#pragma once
#include <cstdint>
#include <string>
#include <utility>

namespace helen::script {
/** @brief Bytes and physical identity observed through the same pinned native file handle; this record does not retain a write lock. */
class FileContentSnapshot final {
public:
    /** @brief Exact bounded file bytes, including an explicitly permitted empty configuration. */
    std::string Bytes;
    /** @brief Volume serial scopes the file index to the filesystem that issued it. */
    const std::uint32_t VolumeSerial;
    /** @brief Native file index distinguishes replacement objects with identical path and content. */
    const std::uint64_t FileIndex;
    /** @brief Requires bytes and identity from one successful native read; no default identity is fabricated. */
    FileContentSnapshot(std::string bytes, std::uint32_t volumeSerial, std::uint64_t fileIndex)
        : Bytes(std::move(bytes)), VolumeSerial(volumeSerial), FileIndex(fileIndex) {}
};
}
