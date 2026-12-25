#pragma once

namespace helen::script {
/** @brief Immutable host-owned finite range and numeric-kind restriction for one event or proposal element. */
class LiveNumberConstraint final {
private:
    /** @brief Inclusive finite lower limit, validated with the upper limit at construction. */
    const double Minimum;
    /** @brief Inclusive finite upper limit; must not precede Minimum. */
    const double Maximum;
    /** @brief Requires an integral double when the bound describes a discrete setting or index. */
    const bool IntegerOnly;
public:
    /** @brief Rejects nonfinite/reversed bounds and integer-only intervals containing no integer. */
    LiveNumberConstraint(double minimum, double maximum, bool integerOnly);
    /** @brief Throws unless the supplied number is finite, inside both bounds and of the approved numeric kind. */
    void Validate(double value) const;
};
}
