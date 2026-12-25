#include "OwnedX86GraphicsTransaction.h"
#include <HelenHook/JsonParser.h>
#include <algorithm>
#include <stdexcept>

namespace helen::script {
OwnedX86GraphicsTransaction::OwnedX86GraphicsTransaction(const GraphicsRecipeAssets& assets,helen::FileWriteRoutingService& routing,
    const std::filesystem::path& original)
    : Thread(MainImageThreadBinding::Parse(assets.Require("ownerThread"))),
      Grant(ReadGrant(assets.Require("configFields"))), Policy(GraphicsTransactionPolicy::Parse(assets.Require("transactionPolicy"),Grant)),
      Overlay(routing,original), Cache(X86ConfigCacheAccess::Parse(assets.Require("configAccess"))),
      UserRoot(X86CountedWideStringBinding::Parse(assets.Require("userRoot"))), Mapping(EngineConfigFileBinding::Parse(assets.Require("configFile"))),
      Payload(MainImagePayloadBinding::Parse(assets.Require("payloadSource"),Int32PayloadLayout::Parse(assets.Require("payloadLayout")),Thread)),
      Control(MainImagePayloadBinding::Parse(assets.Require("controlSource"),Int32PayloadLayout::Parse(assets.Require("controlLayout")),Thread)),
      Mirrors(MainImagePayloadBinding::Parse(assets.Require("mirrorSource"),Int32PayloadLayout::Parse(assets.Require("mirrorLayout")),Thread)),
      Scalar(X86OwnerInt32Binding::Parse(assets.Require("scalar"),Thread)),
      NativeApply(X86NoSavePayloadApply::Parse(assets.Require("apply"),Thread)),
      Rendering(MainImageCodeBinding::Parse(assets.Require("flush")),Thread),
      Window(X86SingleObjectBinding::Parse(assets.Require("viewportOwner"),Thread),X86VtableBinding::Parse(assets.Require("viewportPrimaryType")),
          Int32PayloadLayout::Parse(assets.Require("viewportLayout")),assets.WindowField),
      Viewport(X86ViewportBinding::Parse(Window,X86VtableBinding::Parse(assets.Require("viewportSecondaryType")),assets.Require("viewportObservation"))),
      Renderer(X86RendererBinding::Parse(assets.Require("rendererObservation"),Thread)), Vsync(Renderer),
      Resize(Viewport,MainImageCodeBinding::Parse(assets.Require("resize")),Thread),
      Refresh(Viewport,Renderer,X86RefreshDefinition::Parse(assets.Require("refresh")),MainImageCodeBinding::Parse(assets.Require("resize")),Thread),
      Formats(MainImagePayloadBinding::Parse(assets.Require("formatSource"),Int32PayloadLayout::Parse(assets.Require("formatLayout")),Thread)),
      Codec(NumericStateCodec::Parse(assets.Require("stateCodec"))), Projection(NumericStateProjection::Parse(assets.Require("stateSources"),Payload.Layout)),
      Guards(ConfigPayloadField::Parse(assets.Require("cacheGuards"))), Session(Cache,UserRoot,Mapping,Overlay),
      Application(NativeApply,Payload,Control,assets.ControlField,Mirrors,assets.MirrorMask),
      Settings(Session,Cache.Reader,Payload,Application,Scalar,Rendering,Grant,Policy.ScalarField,Policy.PayloadMask,
          SelectGuards(Guards,assets.PreflightGuardFields),Guards),
      Display(Viewport,Renderer,Vsync,Resize,Refresh,Rendering,Formats,assets.FormatFields),
      Capture(Payload,Viewport,Renderer,Vsync,Scalar,Cache.Reader,Grant.Fields.back(),Projection),
      Transaction(Capture,Session,Settings,Display,Rendering,Payload,Codec,Policy) {}
LiveIniGrant OwnedX86GraphicsTransaction::ReadGrant(std::string_view json) {
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Graphics recipe config authority is not valid JSON"); }
    return LiveIniGrant(*root);
}
std::vector<ConfigPayloadField> OwnedX86GraphicsTransaction::SelectGuards(std::span<const ConfigPayloadField> guards,
    std::span<const std::uint32_t> fields) {
    std::vector<ConfigPayloadField> selected;
    for (const std::uint32_t field : fields) {
        const auto found = std::find_if(guards.begin(),guards.end(),[field](const ConfigPayloadField& guard) { return guard.PayloadField == field; });
        if (found == guards.end()) { throw std::invalid_argument("Preflight cache guard is absent from the recipe guard set"); }
        selected.push_back(*found);
    }
    return selected;
}
void OwnedX86GraphicsTransaction::Preflight(const NativeEventPacket& request,std::span<const double> proposal) { Transaction.Preflight(request,proposal); }
void OwnedX86GraphicsTransaction::Stage() { Transaction.Stage(); }
void OwnedX86GraphicsTransaction::Apply() { Transaction.Apply(); }
void OwnedX86GraphicsTransaction::Verify() { Transaction.Verify(); }
std::vector<double> OwnedX86GraphicsTransaction::Publish() { return Transaction.Publish(); }
std::vector<double> OwnedX86GraphicsTransaction::ReadState() const { return Transaction.ReadState(); }
double OwnedX86GraphicsTransaction::ReadField(std::uint32_t field) const { return Transaction.ReadField(field); }
std::size_t OwnedX86GraphicsTransaction::StateValueCount() const noexcept { return Grant.Fields.size(); }
std::size_t OwnedX86GraphicsTransaction::CatalogCount() const noexcept { return 2; }
std::vector<double> OwnedX86GraphicsTransaction::CaptureCatalog(std::uint32_t catalog) const { return Transaction.CaptureCatalog(catalog); }
}
