#pragma once
#include "MainImageCodeBinding.h"
#include "X86ReturnChain.h"

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Exact native metadata for a TEST EAX,EAX / near-JE refresh decision and its anchored call chain; parses without installing hooks. */
class X86RefreshDefinition final {
public:
    /** @brief Exact eight-byte original decision site, revalidated before any startup splice. */
    const MainImageCodeBinding Site;
    /** @brief Original taken branch destination, independently checked against the encoded displacement. */
    const std::uint32_t SkipRva;
    /** @brief Original fallthrough destination, exactly eight bytes after the decision site. */
    const std::uint32_t RebuildRva;
    /** @brief Required aligned device pointer offset inside the separately validated native renderer. */
    const std::uint32_t DeviceOffset;
    /** @brief Approved engine return-site RVAs; resolution does not grant permission to call them. */
    const std::vector<std::uint32_t> ReturnRvas;
    /** @brief Ordered DWORD return-slot offsets including the final dynamic wrapper anchor. */
    const std::vector<std::uint32_t> FrameOffsets;
    /** @brief Parses only the exact six-member schema within 16 KiB and validates the fixed bridge's instruction semantics. */
    static X86RefreshDefinition Parse(std::string_view json);
    /** @brief Resolves the original taken destination only in committed read/execute main-image storage on x86. */
    std::uintptr_t ResolveSkip() const;
    /** @brief Resolves the original fallthrough destination with the same strict image/code requirements. */
    std::uintptr_t ResolveRebuild() const;
    /** @brief Resolves all engine returns into a bounded native matcher without modifying executable bytes; enclosing admission must establish executable identity. */
    X86ReturnChain ResolveReturnChain() const;
private:
    /** @brief Retains validated native metadata without process reads, publication or installation. */
    explicit X86RefreshDefinition(const JsonValue& root);
    /** @brief Reads nonempty bounded arrays of positive exact DWORD integers without coercion. */
    static std::vector<std::uint32_t> ReadArray(const JsonValue& root, std::string_view name, std::size_t maximum);
    /** @brief Decodes the exact original TEST/JE shape and rejects mismatched/overlapping branch destinations. */
    void RequireBranch(const JsonValue& site) const;
    /** @brief Resolves one nonzero approved RVA as native x86 main-image executable storage, never arbitrary process memory. */
    static std::uintptr_t ResolveExecutable(std::uint32_t rva);
};
}
