#include "LiveOwnerGrant.h"
#include "LiveProfileReader.h"
#include <stdexcept>

namespace helen::script {
LiveOwnerGrant::LiveOwnerGrant(const JsonValue& value) : Recipe(LiveProfileReader::Identifier(value, "recipe")) {
    LiveProfileReader::Object(value, 2);
    if (LiveProfileReader::Text(value, "kind") != "owner-transaction") {
        throw std::invalid_argument("Owner transaction grant has the wrong kind");
    }
}
}
