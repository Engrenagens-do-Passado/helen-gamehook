#include "OwnedX86GraphicsTransaction.h"
#include "ScriptAssetReader.h"
#include "X86GraphicsTransactionFactory.h"
#include <HelenHook/JsonParser.h>
#include <HelenHook/LoadedBuildPack.h>
#include <HelenHook/FileWriteRouteResolver.h>
#include <fstream>
#include <iostream>
#include <memory>
#include <type_traits>
#include <windows.h>

namespace {
/** @brief Keeps construction and preservation checks enabled in optimized fixtures. */
void Require(bool value,const char* message) { if (!value) { throw std::runtime_error(message); } }
/** @brief Constructs the owned graph while recipe bytes are local, proving no parser document lifetime is required by its constructor. */
std::unique_ptr<helen::script::OwnedX86GraphicsTransaction> Construct(const std::string& json,const std::filesystem::path& assets,
    helen::FileWriteRoutingService& routing,const std::filesystem::path& original) {
    const auto recipe = helen::script::GraphicsRecipeAssets::Parse(json,assets);
    return std::make_unique<helen::script::OwnedX86GraphicsTransaction>(recipe,routing,original);
}
/** @brief Admits the actual recipe only from its requesting build and own active route, rejecting foreign/missing route authority. */
void Factory(const std::filesystem::path& assets,const std::filesystem::path& output,helen::FileWriteRoutingService& routing) {
    using namespace helen::script;
    helen::LoadedBuildPack pack;
    pack.Pack.Id = "fixture.graphics";
    pack.Build.Id = "retail";
    pack.Build.Match = {"ShippingPC-BmGame.exe",38758728,"4dac1f5e2ac6710b7378fdce74601f616f4753e3756cb5fda63c7519cc2eb028"};
    pack.PackDirectory = output / "pack";
    pack.BuildDirectory = pack.PackDirectory / "builds/retail";
    const auto recipeDirectory = pack.BuildDirectory / "recipes/graphics.apply";
    Require(std::filesystem::create_directories(recipeDirectory), "Recipe fixture directory was not fresh");
    for (const auto& entry : std::filesystem::directory_iterator(assets)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json") {
            Require(std::filesystem::copy_file(entry.path(),recipeDirectory / entry.path().filename()), "Recipe fixture copy failed");
        }
    }
    pack.Build.FileWriteRoutes = {{"graphics-session","game","settings.ini",helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}};
    const auto grantJson = helen::JsonParser::Parse(R"({"kind":"owner-transaction","recipe":"graphics.apply"})");
    Require(static_cast<bool>(grantJson), "Factory grant fixture malformed");
    const LiveOwnerGrant grant(*grantJson);
    helen::FileWriteRouteResolver resolver(output,output);
    X86GraphicsTransactionFactory factory(resolver,routing);
    NativeEventMailbox source;
    const auto registration = factory.Create(pack,grant,source);
    Require(registration && registration->UsesSource(source) && registration->PackId == "fixture.graphics" &&
        registration->BuildId == "retail" && registration->Recipe == "graphics.apply", "Factory lost own-pack registration identity");
    Require(!registration->Pump(), "Factory constructed or queued a native mutation");
    registration->RequireCatalog(0);
    registration->RequireCatalog(1);
    registration->RequireReadField(12);
    bool catalogRejected=false;
    try { registration->RequireCatalog(2); } catch (const std::invalid_argument&) { catalogRejected=true; }
    Require(catalogRejected,"Graphics factory exposed an undeclared catalog");
    bool alreadyDispatched = false;
    try { registration->EnableMessageDispatch(); } catch (const std::logic_error&) { alreadyDispatched = true; }
    Require(alreadyDispatched, "Graphics factory left native execution without an owner notification");
    pack.Build.FileWriteRoutes.clear();
    bool rejected = false;
    try { (void)factory.Create(pack,grant,source); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected, "Factory borrowed another pack's active route");
    pack.BuildDirectory = assets;
    rejected = false;
    try { (void)factory.Create(pack,grant,source); } catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected, "Factory accepted a build outside the requesting pack");
    const auto startup = factory.TakeStartup();
    Require(startup && startup->Match.Sha256 == pack.Build.Match.Sha256 && startup->Definition.Site.Rva == 11167142,
        "Factory lost its exact build or refresh startup requirement");
    bool lateInstall = false;
    try { startup->Install(); } catch (const std::logic_error&) { lateInstall = true; }
    Require(lateInstall, "Factory startup plan installed outside the executable-entry window");
    bool repeatedTransfer = false;
    try { (void)factory.TakeStartup(); } catch (const std::logic_error&) { repeatedTransfer = true; }
    Require(repeatedTransfer, "Factory transferred startup ownership twice");
}
/** @brief Loads actual retail declarations without any retail executable, checks own-resource lifetime and rejects conflicting composition metadata. */
void Run(const std::filesystem::path& directory,const std::filesystem::path& output) {
    using namespace helen::script;
    static_assert(!std::is_copy_constructible_v<OwnedX86GraphicsTransaction> && !std::is_move_constructible_v<OwnedX86GraphicsTransaction>);
    const auto repository = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    Require(output.parent_path() == repository / "output" && std::filesystem::create_directory(output), "Require fresh owned repository output");
    const auto original = output / "settings.ini";
    const std::string before = "[Fixture]\r\nKeep=unchanged\r\n";
    std::ofstream file(original,std::ios::binary);
    file << before;
    file.close();
    Require(!file.fail(), "Owned fixture original write failed");
    helen::FileWriteRoutingService routing(output / "cache",output);
    DWORD error = 0;
    Require(routing.Initialize({{"graphics-session",original,helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}},error),
        "Owned fixture routing initialization failed");
    const auto json = ScriptAssetReader::Read(directory / "graphics-recipe.json",16384);
    auto transaction = Construct(json,directory,routing,original);
    Require(helen::SessionIniOverlay::ReadBytes(original) == before, "Recipe construction modified original settings");
    transaction.reset();
    auto invalid = json;
    const auto mask = invalid.find("\"mirrorMask\": 692");
    Require(mask != std::string::npos, "Fixture mirror declaration missing");
    invalid.replace(mask,std::string("\"mirrorMask\": 692").size(),"\"mirrorMask\": 1");
    bool rejected = false;
    try { (void)Construct(invalid,directory,routing,original); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected, "Owned composition accepted a mirror field absent from its actual layout");
    invalid = json;
    const auto guard = invalid.find("[63]");
    Require(guard != std::string::npos, "Fixture guard declaration missing");
    invalid.replace(guard,4,"[62]");
    rejected = false;
    try { (void)Construct(invalid,directory,routing,original); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected, "Owned composition fabricated a missing preflight equality guard");
    Require(helen::SessionIniOverlay::ReadBytes(original) == before, "Rejected construction changed original settings");
    Factory(directory,output,routing);
}
}
/** @brief Runs only native declaration construction on fixture-owned files; never loads or launches Batman. */
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 3, "Require asset directory and fresh fixture output");
        Run(std::filesystem::absolute(argv[1]).lexically_normal(),std::filesystem::absolute(argv[2]).lexically_normal());
        std::cout << "OWNED_X86_GRAPHICS_TRANSACTION_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
