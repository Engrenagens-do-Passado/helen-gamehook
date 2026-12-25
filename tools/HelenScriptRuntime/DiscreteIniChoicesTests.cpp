#include "FullStateIniProposal.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Keeps native assertions active in Release fixtures. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Discrete INI choice assertion failed"); }
}
/** @brief Builds a complete actual native grant while varying only its declared discrete domain. */
helen::script::LiveIniGrant Grant(const std::string& choices) {
    const auto value = helen::JsonParser::Parse(std::string(R"({"kind":"session-ini","route":"fixture","allowedMask":1,"fields":[{"section":"Visual","key":"Samples","minimum":1,"maximum":16,"format":"integer","choices":)") + choices + "}]}");
    Require(static_cast<bool>(value));
    return helen::script::LiveIniGrant(*value);
}
/** @brief Exercises actual parsing, native field encoding and full-state validation against holes in an allowed range. */
void Run() {
    const auto grant = Grant("[1,2,4,8,16]");
    for (int choice : {1,2,4,8,16}) { Require(grant.Fields[0].Encode(choice).Value == std::to_wstring(choice)); }
    for (int hole : {3,5,6,7,9,15}) {
        bool rejected = false;
        try { (void)grant.Fields[0].Encode(hole); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    const helen::script::FullStateIniProposal validator(grant);
    const auto edits = validator.Build(std::array<double,1>{1}, std::array<double,2>{1,8});
    Require(edits.size() == 1 && edits[0].Value == L"8");
    bool invalidProposal = false;
    try { (void)validator.Build(std::array<double,1>{1}, std::array<double,2>{1,3}); }
    catch (const std::invalid_argument&) { invalidProposal = true; }
    Require(invalidProposal);
    bool invalidBaseline = false;
    try { (void)validator.Build(std::array<double,1>{3}, std::array<double,2>{0,3}); }
    catch (const std::invalid_argument&) { invalidBaseline = true; }
    Require(invalidBaseline);
    for (const char* invalid : {"[]", "null", "true", "[1,1]", "[0,1]", "[1,17]", "[1,2.5]", "[1,\"2\"]", "[2147483648]"}) {
        bool rejected = false;
        try { (void)Grant(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
}
/** @brief Runs pure native grant tests with no game/filesystem access and process-local crash suppression. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "DISCRETE_INI_CHOICES_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
