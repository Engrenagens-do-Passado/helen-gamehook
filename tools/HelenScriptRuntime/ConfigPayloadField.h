#pragma once
#include "IniNumericBinding.h"
#include <utility>
#include <stdexcept>
#include <string_view>

namespace helen::script {
/** @brief Native-approved equality link between one required cache entry and one declared captured payload field. */
class ConfigPayloadField final {
public:
    /** @brief Fixed cache section/key, representation and valid native domain; never selected by script output. */
    const IniNumericBinding Config;
    /** @brief Field identity within the separately approved payload layout; not a memory address or offset. */
    const std::uint32_t PayloadField;
    /** @brief Parses one to 31 explicit equality links from a bounded native document, rejecting duplicate IDs/keys and unknown members. */
    static std::vector<ConfigPayloadField> Parse(std::string_view json);
    /** @brief Retains immutable native declarations and refuses field identities outside the bounded payload schema. */
    ConfigPayloadField(IniNumericBinding config, std::uint32_t payloadField)
        : Config(std::move(config)), PayloadField(payloadField) {
        if (PayloadField > 63) { throw std::invalid_argument("Config/payload field identity exceeds its bound"); }
    }
};
}
