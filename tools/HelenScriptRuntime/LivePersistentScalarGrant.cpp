#include "LivePersistentScalarGrant.h"
#include "LiveProfileReader.h"
#include <limits>
#include <stdexcept>

namespace helen::script {
LivePersistentScalarGrant::LivePersistentScalarGrant(const JsonValue& value)
    : Setting(LiveProfileReader::Identifier(value, "setting")), Slot(LiveProfileReader::Identifier(value, "slot")),
      Minimum(static_cast<std::int32_t>(LiveProfileReader::Integer(value, "minimum", -2147483648.0, 2147483647.0))),
      Maximum(static_cast<std::int32_t>(LiveProfileReader::Integer(value, "maximum", -2147483648.0, 2147483647.0))),
      ScalarMinimum(LiveProfileReader::Number(value, "scalarMinimum")), ScalarMaximum(LiveProfileReader::Number(value, "scalarMaximum")) {
    LiveProfileReader::Object(value, 7);
    if (LiveProfileReader::Text(value, "kind") != "persistent-ini-scalar" || Minimum > Maximum || ScalarMinimum > ScalarMaximum ||
        ScalarMinimum < static_cast<double>(std::numeric_limits<float>::lowest()) ||
        ScalarMaximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Persistent scalar grant requires ordered int32 and float32 bounds");
    }
}
}
