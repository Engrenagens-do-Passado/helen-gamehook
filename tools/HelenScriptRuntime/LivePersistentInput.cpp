#include "LivePersistentInput.h"
#include "LiveProfileReader.h"
#include <stdexcept>

namespace helen::script {
LivePersistentInput::LivePersistentInput(const JsonValue& value)
    : Setting(LiveProfileReader::Identifier(value, "setting")) {
    LiveProfileReader::Object(value, 2);
    if (LiveProfileReader::Text(value, "kind") != "persistent-ini") {
        throw std::invalid_argument("Initialization input kind is not supported");
    }
}
}
