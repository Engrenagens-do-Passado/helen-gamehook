#include "GraphicsTransactionPolicy.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <array>
#include <cmath>

namespace helen::script {
GraphicsTransactionPolicy GraphicsTransactionPolicy::Parse(std::string_view json,const LiveIniGrant& grant) {
    if (json.empty() || json.size()>8192 || grant.Fields.size()<7) { throw std::invalid_argument("Graphics policy requires bounded data and six direct roles plus auxiliary state"); }
    const auto root=JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Graphics policy requires valid JSON"); }
    LiveProfileReader::Object(*root,9);
    return GraphicsTransactionPolicy(*root,grant);
}
GraphicsTransactionPolicy::GraphicsTransactionPolicy(const JsonValue& root,const LiveIniGrant& grant)
    : Grant(grant),EventId(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"eventId",1,4294967295.0))),
      PayloadMask(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"payloadMask",1,2147483647.0))),
      DerivedTriggers(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"derivedTriggers",0,2147483647.0))),
      FullscreenField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"fullscreenField",0,static_cast<double>(grant.Fields.size()-2)))),
      VsyncField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"vsyncField",0,static_cast<double>(grant.Fields.size()-2)))),
      SamplesField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"samplesField",0,static_cast<double>(grant.Fields.size()-2)))),
      ScalarField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"scalarField",0,static_cast<double>(grant.Fields.size()-2)))),
      WidthField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"widthField",0,static_cast<double>(grant.Fields.size()-2)))),
      HeightField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"heightField",0,static_cast<double>(grant.Fields.size()-2)))) {
    const std::array<std::uint32_t,6> roles{FullscreenField,VsyncField,SamplesField,ScalarField,WidthField,HeightField};
    std::uint32_t seen=0;
    for (std::uint32_t role : roles) {
        const std::uint32_t bit=std::uint32_t{1} << role;
        if ((seen & bit)!=0 || (Grant.AllowedMask & bit)==0) { throw std::invalid_argument("Graphics roles repeat or exceed writable field authority"); }
        seen|=bit;
    }
    const std::uint32_t scalar=std::uint32_t{1} << ScalarField;
    const std::uint32_t auxiliary=std::uint32_t{1} << (Grant.Fields.size()-1);
    if ((PayloadMask & ~Grant.AllowedMask)!=0 || (PayloadMask & (scalar | auxiliary))!=0 ||
        (seen & ~scalar & ~PayloadMask)!=0 || (DerivedTriggers & ~PayloadMask)!=0) {
        throw std::invalid_argument("Graphics payload/derived masks conflict with native role authority");
    }
}
D3d9DisplayRequest GraphicsTransactionPolicy::Display(std::span<const double> proposal) const {
    if (proposal.size()!=Grant.Fields.size()+1 || !std::isfinite(proposal[0]) || std::trunc(proposal[0])!=proposal[0] ||
        proposal[0]<0 || proposal[0]>2147483647.0) { throw std::invalid_argument("Graphics display proposal has invalid shape or mask"); }
    const auto mask=static_cast<std::uint32_t>(proposal[0]);
    if ((mask & ~Grant.AllowedMask)!=0) { throw std::invalid_argument("Graphics display proposal exceeds field authority"); }
    for (std::size_t index=0; index<Grant.Fields.size(); ++index) { (void)Grant.Fields[index].Encode(proposal[index+1]); }
    const double vsync=proposal[VsyncField+1];
    if (vsync!=0 && vsync!=1) { throw std::invalid_argument("Graphics VSync role requires a canonical Boolean"); }
    return D3d9DisplayRequest(static_cast<int>(proposal[WidthField+1]),static_cast<int>(proposal[HeightField+1]),
        static_cast<int>(proposal[FullscreenField+1]),vsync==1,static_cast<int>(proposal[SamplesField+1]),
        (mask & (std::uint32_t{1} << VsyncField))!=0,(mask & (std::uint32_t{1} << SamplesField))!=0);
}
}
