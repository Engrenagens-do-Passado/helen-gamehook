#include "LiveScalarGrant.h"
#include "LiveProfileReader.h"
#include <limits>
#include <stdexcept>
namespace helen::script {
LiveScalarGrant::LiveScalarGrant(const JsonValue& value)
    : Slot(LiveProfileReader::Identifier(value, "slot")), Minimum(LiveProfileReader::Number(value, "minimum")),
      Maximum(LiveProfileReader::Number(value, "maximum")) {
    LiveProfileReader::Object(value, 4);
    if (LiveProfileReader::Text(value, "kind") != "scalar" || Minimum > Maximum ||
        Minimum < static_cast<double>(std::numeric_limits<float>::lowest()) || Maximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Scalar grant requires ordered finite float32 bounds");
    }
}
}
