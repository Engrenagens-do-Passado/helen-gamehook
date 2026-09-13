#include "PinnedWorkerImage.h"
#include <windows.h>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {
/** @brief Verifies approval and actual Windows sharing-denial behavior against a disposable known-content file. */
class PinnedWorkerImageTests final {
public:
    /** @brief Requires the named identity or lifetime invariant without displaying Windows crash dialogs. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires a bad approval or path to fail before exposing a launchable image. */
    static void Reject(const std::filesystem::path& path, std::string_view digest) {
        bool rejected = false;
        try { helen::script::PinnedWorkerImage image(path, digest); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Unapproved worker identity was accepted");
    }
    /** @brief Verifies the published SHA-256 of ASCII abc, denies mutation while pinned and releases ownership on exit. */
    static void Run(const std::filesystem::path& path) {
        constexpr std::string_view digest = "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD";
        {
            helen::script::PinnedWorkerImage image(path, digest);
            Require(image.GetPath() == path, "Approved worker path changed");
            helen::sandbox::NativeHandle writer(CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                nullptr, OPEN_EXISTING, 0, nullptr));
            const DWORD error = GetLastError();
            Require(writer.Get() == INVALID_HANDLE_VALUE && error == ERROR_SHARING_VIOLATION, "Pinned worker still permits content replacement");
            helen::sandbox::NativeHandle remover(CreateFileW(path.c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                nullptr, OPEN_EXISTING, 0, nullptr));
            Require(remover.Get() == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION, "Pinned worker still permits namespace replacement");
        }
        {
            helen::sandbox::NativeHandle writer(CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                nullptr, OPEN_EXISTING, 0, nullptr));
            Require(writer.Get() != INVALID_HANDLE_VALUE, "Image pin leaked after owner destruction");
        }
        Reject(path, "");
        Reject(path, std::string(64, '0'));
        Reject(path, std::string(64, 'Z'));
        Reject(path.filename(), digest);
        Reject(path.parent_path() / L"missing-worker.exe", digest);
    }
};
}
/** @brief Requires one disposable file containing exactly ASCII abc; tests do not modify its contents. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 2) { throw std::invalid_argument("Require the generated abc fixture path"); }
        PinnedWorkerImageTests::Run(arguments[1]);
        std::puts("{\"suite\":\"PinnedWorkerImage\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "PINNED_IMAGE_FAILURE: %s\n", error.what());
        return 1;
    }
}
