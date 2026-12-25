#include <windows.h>
#include <string_view>
#include "WorkerBridgeClient.h"
#include <system_error>
#include "../../tests/HelenSandboxProof.Tests/NativeHostileProbe.h"
#include "../../tests/HelenSandboxProof.Tests/WinsockSetupFailure.h"
/** @brief Native worker fixture entry; returns a distinctive status after execution in its restricted token. */
int wmain(int argc,wchar_t** argv) {
    SetErrorMode(0x8003);
    if (argc!=2) { return 2; }
    try {
        const std::wstring argument=argv[1];
        if (argument.starts_with(L"live|")) {
            return static_cast<int>(helen::sandbox::tests::NativeHostileProbe::RunPreparedNetwork(argument));
        }
        if (argument.starts_with(L"hostile|")) {
            const size_t split=argument.find(L'|',8);
            if (split==std::wstring::npos) { return 4; }
            return static_cast<int>(helen::sandbox::tests::NativeHostileProbe::Run(argument.substr(8,split-8),argument.substr(split+1)));
        }
        if (std::wstring_view(argv[1]).starts_with(L"bridge|")) { return helen::sandbox::WorkerBridgeClient::Run(argv[1]); }
    } catch (const helen::sandbox::tests::WinsockSetupFailure& error) { OutputDebugStringA(error.what()); return static_cast<int>(0x40000000U|static_cast<unsigned>(error.code().value())); }
    catch (const std::system_error& error) { OutputDebugStringA(error.what()); return 1000+error.code().value(); }
    catch (const std::exception&) { return 3; }
    if (std::wstring_view(argv[1])==L"hang") { Sleep(INFINITE); }
    return 42;
}
