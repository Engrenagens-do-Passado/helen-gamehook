#pragma once
#include "MainImageCodeBinding.h"
#include "X86MainImagePointerBinding.h"
#include "MainImageThreadBinding.h"
#include "ConfigCacheIdentity.h"
#include <cstdint>
#include <string>
#include <thread>
#include <span>
#include <vector>
#include <optional>

namespace helen::script {
class IniNumericBinding;
class ConfigPayloadField;
class Int32PayloadLayout;
/** @brief Native-only fixed-ABI reader; the enclosing recipe must prove receiver type/lifetime and game-thread identity. */
class X86ConfigCacheReader final {
private:
    /** @brief Approved Boolean getter bytes, revalidated before each native invocation. */
    const MainImageCodeBinding BooleanGetter;
    /** @brief Approved signed-integer getter bytes, revalidated alongside the Boolean entry. */
    const MainImageCodeBinding IntegerGetter;
    /** @brief Approved native-only cache slot, observed around each getter invocation. */
    const X86MainImagePointerBinding CacheBinding;
    /** @brief Required initialized engine-thread authority, rechecked around native getter calls. */
    const MainImageThreadBinding EngineThread;
    /** @brief Construction thread is the only allowed caller; it must already be the engine owner thread. */
    const std::thread::id Owner;
public:
    /** @brief Captures trusted bindings without invoking code; refuses non-x86 builds explicitly. */
    X86ConfigCacheReader(MainImageCodeBinding booleanGetter, MainImageCodeBinding integerGetter,
        X86MainImagePointerBinding cacheBinding, MainImageThreadBinding engineThread);
    /** @brief Captures the required cache identity on the initialized owner thread without invoking getters or reading settings. */
    ConfigCacheIdentity CaptureIdentity() const;
    /** @brief Rejects foreign snapshots, changed cache owners and invalid engine-thread state without invoking cache code. */
    void RequireIdentity(const ConfigCacheIdentity& identity) const;
    /** @brief Reads a required canonical Boolean through the fixed getter; never substitutes a default. */
    bool ReadBoolean(const std::wstring& section, const std::wstring& key, const std::wstring& filename) const;
    /** @brief Reads a required signed 32-bit value through the approved cache slot, without exposing its pointer. */
    std::int32_t ReadInteger(const std::wstring& section, const std::wstring& key, const std::wstring& filename) const;
    /** @brief Reads a declared native field through its matching ABI; preserves raw integers without applying write bounds or normalization. */
    std::int32_t ReadField(const IniNumericBinding& field, const std::wstring& filename) const;
    /** @brief Returns absence only for an engine-reported missing entry; invalid values and unsafe native bindings still throw. */
    std::optional<std::int32_t> ReadAvailableField(const IniNumericBinding& field, const std::wstring& filename) const;
    /** @brief Captures one to 31 required raw fields in declaration order under one cache identity; any failure returns no partial result. */
    std::vector<std::int32_t> ReadFields(std::span<const IniNumericBinding> fields, const std::wstring& filename) const;
    /** @brief Requires one to 31 declared cache/payload equalities, including readonly fields; validates all payload inputs before getters and never reloads or applies. */
    void RequirePayload(std::span<const ConfigPayloadField> fields, const Int32PayloadLayout& layout,
        std::span<const std::byte> payload, const std::wstring& filename) const;
private:
    /** @brief Requires a present result from the checked native getter, preserving existing fail-fast Apply reads. */
    std::int32_t Read(const std::wstring& section, const std::wstring& key,
        const std::wstring& filename, bool boolean) const;
    /** @brief Checks thread, strings, code and receiver, then distinguishes native absence from a valid raw value without catching failures. */
    std::optional<std::int32_t> ReadAvailable(const std::wstring& section, const std::wstring& key,
        const std::wstring& filename, bool boolean) const;
    /** @brief Rejects empty, overlong or embedded-NUL arguments rather than silently truncating engine input. */
    static void RequireText(const std::wstring& text);
};
}
