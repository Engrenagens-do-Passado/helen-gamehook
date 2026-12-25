#include "LiveMenuProfile.h"
#include "LiveProfileReader.h"
#include <stdexcept>

namespace helen::script {
LiveMenuProfile::LiveMenuProfile(const JsonValue& value, std::span<const LiveEventProfile> events)
    : InterfaceId(LiveProfileReader::Identifier(value, "interface")), Bindings(ReadBindings(value, events)) {
    LiveProfileReader::Object(value, 2);
    if (InterfaceId.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Live menu interface identity must match the lowercase pack namespace");
    }
}
std::vector<LiveMenuBinding> LiveMenuProfile::ReadBindings(const JsonValue& value, std::span<const LiveEventProfile> events) {
    std::vector<LiveMenuBinding> bindings;
    for (const JsonValue& entry : LiveProfileReader::Array(value, "bindings", 64)) {
        const LiveMenuBinding binding(entry);
        for (const LiveMenuBinding& previous : bindings) {
            if (previous.Name == binding.Name) { throw std::invalid_argument("Duplicate live menu callback name"); }
        }
        if (binding.Kind == LiveMenuBinding::Operation::Submit) {
            const LiveEventProfile* target = nullptr;
            for (const LiveEventProfile& event : events) {
                if (event.Name == binding.Target) { target = &event; break; }
            }
            if (!target || target->Initialization) {
                throw std::invalid_argument("Menu submission requires an ordinary event in the same approved profile");
            }
        }
        if (LiveMenuBinding::UsesOwnerRecipe(binding.Kind)) {
            std::size_t matches=0;
            for (const LiveEventProfile& event : events) {
                const auto* owner=std::get_if<LiveOwnerGrant>(&event.Target);
                if (owner && owner->Recipe==binding.Target) { ++matches; }
            }
            if (matches!=1) { throw std::invalid_argument("Menu native read requires one own-profile recipe event"); }
        }
        bindings.push_back(binding);
    }
    if (bindings.empty()) { throw std::invalid_argument("Menu approval requires explicit callback bindings"); }
    return bindings;
}
}
