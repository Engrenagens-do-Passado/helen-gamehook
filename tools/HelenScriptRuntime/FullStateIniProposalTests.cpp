#include "FullStateIniProposal.h"
#include "NumericStateCodec.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Keeps assertions active in optimized builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Full-state INI assertion failed"); }
}
/** @brief Uses parsed native grants and literal expected edits to catch sparse/full-state confusion and unauthorized changes. */
void Run() {
    const auto json = helen::JsonParser::Parse(R"({"kind":"session-ini","route":"fixture","allowedMask":3,"fields":[
        {"section":"Visual","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"},
        {"section":"Visual","key":"Quality","minimum":1,"maximum":4,"format":"integer"},
        {"section":"Visual","key":"ReadOnly","minimum":0,"maximum":1,"format":"boolean"}]})");
    Require(static_cast<bool>(json));
    const helen::script::LiveIniGrant grant(*json);
    const helen::script::FullStateIniProposal validator(grant);
    const auto codec = helen::script::NumericStateCodec::Parse(R"({"fields":[
        {"minimum":0,"maximum":1},
        {"minimum":0,"maximum":1,"mapping":[{"menu":0,"native":2,"aliases":[0]},{"menu":1,"native":4}]}]})");
    const std::array<double,3> captured{0,0,1};
    const std::array<double,2> menu{0,0};
    Require(validator.BuildFromMenuBaseline(codec,captured,menu,std::array<double,4>{0,0,2,1}).empty());
    const auto normalizedEdit = validator.BuildFromMenuBaseline(codec,captured,menu,std::array<double,4>{2,0,4,1});
    Require(normalizedEdit.size()==1 && normalizedEdit[0].Key==L"Quality" && normalizedEdit[0].Value==L"4");
    bool staleRejected = false;
    try { (void)validator.BuildFromMenuBaseline(codec,captured,std::array<double,2>{1,0},std::array<double,4>{0,0,2,1}); }
    catch (const std::runtime_error&) { staleRejected = true; }
    Require(staleRejected);
    bool omittedNativeField = false;
    try { (void)validator.BuildFromMenuBaseline(codec,std::array<double,2>{0,0},menu,std::array<double,4>{0,0,2,1}); }
    catch (const std::invalid_argument&) { omittedNativeField = true; }
    Require(omittedNativeField);
    bool ignoredActualTail = false;
    try { (void)validator.BuildFromMenuBaseline(codec,captured,menu,std::array<double,4>{0,0,2,0}); }
    catch (const std::invalid_argument&) { ignoredActualTail = true; }
    Require(ignoredActualTail);
    const std::array<double,6> request{3,0,0,1,1,1};
    const auto requestedEdits = validator.BuildFromRequest(codec,captured,request,std::array<double,4>{3,1,4,1},1);
    Require(requestedEdits.size()==2 && requestedEdits[0].Key==L"Enabled" && requestedEdits[1].Value==L"4");
    for (const std::array<double,6>& invalidRequest : {
        std::array<double,6>{1,0,0,1,1,1}, {3,1,0,1,1,1}, {3,0,0,1,0,1}, {3,0,0,1,1,0},
        {4,0,0,1,1,1}, {1.5,0,0,1,1,1}}) {
        bool requestRejected = false;
        try { (void)validator.BuildFromRequest(codec,captured,invalidRequest,std::array<double,4>{3,1,4,1},1); }
        catch (const std::exception&) { requestRejected=true; }
        Require(requestRejected);
    }
    bool truncatedRequest = false;
    try { (void)validator.BuildFromRequest(codec,captured,std::span(request).first(5),std::array<double,4>{3,1,4,1},1); }
    catch (const std::invalid_argument&) { truncatedRequest=true; }
    Require(truncatedRequest);
    const std::array<double, 3> baseline{0, 2, 0};
    const auto edits = validator.Build(baseline, std::array<double, 4>{3, 1, 4, 0});
    Require(edits.size() == 2 && edits[0].Section == L"Visual" && edits[0].Key == L"Enabled" && edits[0].Value == L"True" &&
        edits[1].Key == L"Quality" && edits[1].Value == L"4");
    Require(validator.Build(baseline, std::array<double, 4>{0, 0, 2, 0}).empty());
    const auto single = validator.Build(baseline, std::array<double, 4>{1, 1, 2, 0});
    Require(single.size() == 1 && single[0].Key == L"Enabled");
    for (const std::array<double, 4>& invalid : {
        std::array<double,4>{0,1,2,0}, {3,1,2,0}, {4,0,2,1}, {0,0,2,1}, {0,0,9,0},
        {1.5,1,2,0}, {-1,0,2,0}, {2147483648.0,0,2,0}, {1,0.5,2,0},
        {0,0,std::numeric_limits<double>::infinity(),0}}) {
        bool rejected = false;
        try { (void)validator.Build(baseline, invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    bool badBaseline = false;
    try { (void)validator.Build(std::array<double,3>{0,9,0}, std::array<double,4>{2,0,2,0}); }
    catch (const std::invalid_argument&) { badBaseline = true; }
    Require(badBaseline);
    bool shape = false;
    try { (void)validator.Build(baseline, std::array<double,1>{0}); } catch (const std::invalid_argument&) { shape = true; }
    Require(shape);
}
}
/** @brief Runs pure native validation tests without game, worker or file access. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "FULL_STATE_INI_PROPOSAL_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
