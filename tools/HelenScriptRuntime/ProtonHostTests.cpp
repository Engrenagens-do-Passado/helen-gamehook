#include "PreparedLiveHost.h"
#include "PinnedWorkerImage.h"
#include <array>
#include <string_view>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace {
using namespace helen::script;

/** @brief Restricts the Proton transport test to the five menu operations exposed by the Asylum caption pack. */
std::vector<LiveEventContract> Contracts() {
    const LiveNumberConstraint toggle(0, 1, true);
    const LiveNumberConstraint opacity(0, 4, true);
    return {
        {23, {{0, 5, true}}, {{5, 10, true}, {1, 8, false}}},
        {41, {toggle}, {toggle}}, {42, {toggle}, {toggle}}, {43, {toggle}, {toggle}},
        {44, {opacity}, {opacity}}
    };
}

/** @brief Checks the original handler over a real retained session, including confirmed exit of the Linux process. */
void Exchange(const PinnedWorkerImage& worker, const std::string& digest, const char* path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) { throw std::runtime_error("Cannot read subtitle handler"); }
    const std::string source(std::istreambuf_iterator<char>{stream}, {});
    PreparedLiveHost host(worker, digest, Contracts());
    host.Initialize(source);
    constexpr std::array<double, 6> scales{1, 1.5, 2, 4, 6, 8};
    for (std::size_t index = 0; index < scales.size(); ++index) {
        const double choice = static_cast<double>(index);
        if (host.Dispatch(23, std::array<double, 1>{choice}) != std::vector<double>{5 + choice, scales[index]}) {
            throw std::runtime_error("Incorrect caption size");
        }
    }
    for (std::uint32_t event = 41; event <= 44; ++event) {
        for (int i = 0; i <= (event == 44 ? 4 : 1); ++i) {
            const double choice = static_cast<double>(i);
            if (host.Dispatch(event, std::array<double, 1>{choice}) != std::vector<double>{choice}) {
                throw std::runtime_error("Incorrect accessibility toggle or opacity");
            }
        }
    }
    host.Close();
}

/** @brief Requires a dead interpreter to reject the active event and leave the host permanently closed to new work. */
void RejectFailure(const PinnedWorkerImage& worker, const std::string& digest) {
    PreparedLiveHost host(worker, digest, Contracts());
    host.Initialize("helen.onEvent(()=>{throw Error('intentional test failure')});");
    try {
        host.Dispatch(41, std::array<double, 1>{1});
        throw std::logic_error("Worker failure was accepted");
    } catch (const std::runtime_error& error) {
        if (std::string_view(error.what()).find("disconnected") == std::string_view::npos) { throw; }
        try {
            host.Dispatch(41, std::array<double, 1>{0});
        } catch (const std::logic_error&) {
            return;
        }
    }
    throw std::runtime_error("Failed session accepted a second request");
}

/** @brief Ensures a different broker digest aborts before script initialization. */
void RejectMismatch(const PinnedWorkerImage& worker, std::string digest) {
    digest[0] = digest[0] == '0' ? '1' : '0';
    PreparedLiveHost host(worker, digest, Contracts());
    try {
        host.Initialize("helen.onEvent(()=>[0]);");
    } catch (const std::runtime_error& error) {
        if (std::string_view(error.what()).find("digest mismatch") != std::string_view::npos) { return; }
        throw;
    }
    throw std::runtime_error("Unapproved broker accepted");
}
}

/** @brief Runs in Proton with explicit paths to the pinned native worker and the original subtitle menu handler. */
int main(int argc, char** argv) {
    try {
        if (argc != 4) { throw std::invalid_argument("Expected worker path, SHA-256 and handler path"); }
        const PinnedWorkerImage worker(std::filesystem::absolute(argv[1]), argv[2]);
        Exchange(worker, argv[2], argv[3]);
        RejectFailure(worker, argv[2]);
        RejectMismatch(worker, argv[2]);
        std::puts("PROTON_HOST_PASS captions=17 graceful_exit=1 worker_failure=1 digest_rejected=1");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
