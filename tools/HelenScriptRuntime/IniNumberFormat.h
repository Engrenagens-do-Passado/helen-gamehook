#pragma once
namespace helen::script {
/** @brief Native-approved formatting for an integral INI field; not selectable by worker results. */
enum class IniNumberFormat {
    /** @brief Signed base-ten integer spelling without locale-dependent separators. */
    Integer,
    /** @brief Exact True/False spelling, with only numeric one/zero accepted. */
    Boolean
};
}
