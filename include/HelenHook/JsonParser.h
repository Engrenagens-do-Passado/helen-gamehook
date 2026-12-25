#pragma once

#include <optional>
#include <string_view>

#include <HelenHook\JsonValue.h>

namespace helen
{
    /**
     * @brief Parses JSON text into a lightweight tree for pack loading.
     */
    class JsonParser
    {
    public:
        /** @brief Parses complete JSON, rejecting duplicate object keys and nesting beyond 64 active values. */
        static std::optional<JsonValue> Parse(std::string_view text);
    };
}
