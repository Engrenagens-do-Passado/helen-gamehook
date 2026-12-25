#pragma once

namespace helen::script {
class X86ConfigCacheReader;
/** @brief Native-only cache identity retained across transaction phases; never grants script pointer access or owns the receiver. */
class ConfigCacheIdentity final {
    friend class X86ConfigCacheReader;
private:
    /** @brief Required originating reader must outlive this identity and cannot be substituted by equivalent metadata. */
    const X86ConfigCacheReader& Binding;
    /** @brief Required borrowed cache object whose destruction must be excluded by the native caller. */
    void* const Object;
    /** @brief Only a checked native reader can construct this identity. */
    ConfigCacheIdentity(const X86ConfigCacheReader& binding,void* object) : Binding(binding),Object(object) {}
};
}
