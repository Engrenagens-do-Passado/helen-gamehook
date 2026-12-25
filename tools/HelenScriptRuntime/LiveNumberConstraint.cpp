#include "LiveNumberConstraint.h"
#include <cmath>
#include <stdexcept>

namespace helen::script {
LiveNumberConstraint::LiveNumberConstraint(double minimum, double maximum, bool integerOnly)
    : Minimum(minimum), Maximum(maximum), IntegerOnly(integerOnly) {
    if (!std::isfinite(Minimum) || !std::isfinite(Maximum) || Minimum > Maximum ||
        (IntegerOnly && std::ceil(Minimum) > Maximum)) {
        throw std::invalid_argument("Live number constraint has invalid bounds");
    }
}
void LiveNumberConstraint::Validate(double value) const {
    if (!std::isfinite(value) || value < Minimum || value > Maximum || (IntegerOnly && std::trunc(value) != value)) {
        throw std::invalid_argument("Live value violates its host-approved numeric constraint");
    }
}
}
