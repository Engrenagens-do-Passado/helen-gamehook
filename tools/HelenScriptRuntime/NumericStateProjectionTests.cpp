#include "NumericStateProjection.h"
#include "NumericStateCodec.h"
#include "FullStateIniProposal.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Keeps checks active in Release, including malformed native approval refusal. */
void Require(bool value) { if (!value) { throw std::runtime_error("Numeric state projection assertion failed"); } }
/** @brief Loads explicit fixture metadata; no game process or file writes are involved. */
std::string Read(const std::string& path) {
    std::ifstream input(path);
    Require(static_cast<bool>(input));
    return std::string(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
}
/** @brief Catches payload fields overriding actual native observations and incorrect retail field ordering. */
void Run(const std::string& root) {
    using namespace helen::script;
    const auto layout = Int32PayloadLayout::Parse(Read(root+"/settings-payload.json"));
    const auto projection = NumericStateProjection::Parse(Read(root+"/state-sources.json"),layout);
    Require(projection.RequireSource(3).Kind==NumericStateSourceKind::Payload && projection.RequireSource(3).Index==3 &&
        projection.RequireSource(12).Kind==NumericStateSourceKind::Observation && projection.RequireSource(12).Index==3);
    bool fieldRejected=false;
    try { (void)projection.RequireSource(15); } catch (const std::invalid_argument&) { fieldRejected=true; }
    Require(fieldRejected);
    std::array<std::byte,684> payload;
    payload.fill(std::byte{0xa5});
    const std::array<std::size_t,13> offsets{580,540,584,52,588,40,60,72,96,48,680,572,576};
    const std::array<std::int32_t,13> values{1,0,0,1,0,1,0,1,1,0,0,640,480};
    for (std::size_t index=0; index<offsets.size(); ++index) {
        std::memcpy(payload.data()+offsets[index],&values[index],sizeof(std::int32_t));
    }
    const std::array<double,6> actual{0,1,2,1920,1080,2};
    const std::vector<double> expected{0,1,0,1,0,1,0,1,1,0,2,0,1920,1080,2};
    Require(projection.Project(payload,actual)==expected);
    const auto codec = NumericStateCodec::Parse(Read(root+"/state-codec.json"));
    const auto fields = helen::JsonParser::Parse(Read(root+"/config-fields.json"));
    Require(static_cast<bool>(fields));
    const LiveIniGrant grant(*fields);
    const FullStateIniProposal validator(grant);
    const std::array<double,14> menu{0,1,0,1,0,1,0,1,0,0,2,0,1920,1080};
    const std::array<double,16> noChange{0,0,1,1,1,0,1,0,1,1,0,2,0,1920,1080,2};
    Require(validator.BuildFromMenuBaseline(codec,projection.Project(payload,actual),menu,noChange).empty());
    for (const std::string& invalid : {
        std::string(R"({"observationCount":1,"fields":[{"payload":10}]})"),
        std::string(R"({"observationCount":1,"fields":[{"observation":1}]})"),
        std::string(R"({"observationCount":1,"fields":[{"source":0}]})"),
        std::string(R"({"observationCount":1,"fields":[{"payload":2,"observation":0}]})"),
        std::string(R"({"observationCount":0,"fields":[]})")}) {
        bool rejected = false;
        try { (void)NumericStateProjection::Parse(invalid,layout); } catch (const std::invalid_argument&) { rejected=true; }
        Require(rejected);
    }
    bool rejected = false;
    try { (void)projection.Project(std::span(payload).first(683),actual); } catch (const std::invalid_argument&) { rejected=true; }
    Require(rejected);
    rejected = false;
    try { (void)projection.Project(payload,std::span(actual).first(5)); } catch (const std::invalid_argument&) { rejected=true; }
    Require(rejected);
    for (double bad : {0.5,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN(),2147483648.0}) {
        auto invalid = actual; invalid[0] = bad;
        rejected = false;
        try { (void)projection.Project(payload,invalid); } catch (const std::invalid_argument&) { rejected=true; }
        Require(rejected);
    }
}
}
/** @brief Runs pure captured-state projection checks without UI, worker or engine side effects. */
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc==2); Run(argv[1]); std::cout<<"NUMERIC_STATE_PROJECTION_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
