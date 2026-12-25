#pragma once
#include "../LiveWorkerSupervisor.h"
#include "GraphicsWorkerCase.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace helen::script::tests {
/** @brief Exercises the actual compiled graphics entry through the restricted worker and production supervisor/mailbox without native mutation. */
class GraphicsWorkerFixture final {
public:
    /** @brief Runs sixteen independently checked exchanges using compiled source and actual detail baselines, then verifies clean worker shutdown. */
    static void Run(const PinnedWorkerImage& image, PSID sid, const std::string& source) {
        NativeEventMailbox mailbox;
        const LiveNumberConstraint number(0, 2147483647, true);
        std::vector<LiveEventContract> contracts;
        std::vector<LiveNumberConstraint> inputs(29,number);
        inputs.emplace_back(0,2,true);
        contracts.emplace_back(31, inputs, std::vector<LiveNumberConstraint>(16, number));
        LiveWorkerSupervisor supervisor(mailbox, image, sid, contracts);
        supervisor.Start(source);
        const std::array<GraphicsWorkerCase, 16> cases{{
            {0,0,0,0,0,0}, {0,1,1,1,0,0}, {1,0,0,2,0,0}, {2,5,16,4,0,0},
            {3,1,1,16392,1,0}, {4,1,1,16400,1,0}, {5,1,1,16416,1,0}, {6,1,1,16448,1,0},
            {7,1,1,16512,1,0}, {8,1,0,16640,1,0}, {9,1,1,16896,2,0}, {10,2,2,1024,0,0},
            {12,2560,2560,4096,0,0}, {13,1440,1440,8192,0,0},
            {0,0,0,0,2,2}, {3,1,1,8,1,1}}};
        for (const GraphicsWorkerCase& expected : cases) { Exchange(mailbox, supervisor, expected); }
        supervisor.Stop();
    }
private:
    /** @brief Submits without blocking the producer API; only this test harness waits on the explicit completion/stop handles. */
    static void Exchange(NativeEventMailbox& mailbox, LiveWorkerSupervisor& supervisor, const GraphicsWorkerCase& expected) {
        const std::array<double, 14> baseline{0,1,0,0,0,0,0,0,0,0,0,0,1920,1080};
        std::array<double, 30> request;
        request[0] = 14335;
        std::copy(baseline.begin(), baseline.end(), request.begin() + 1);
        std::copy(baseline.begin(), baseline.end(), request.begin() + 15);
        request[15 + expected.Field] = expected.MenuValue;
        request[29] = expected.BaselineDetailMode;
        std::array<double, 16> result{0,0,1,1,0,0,0,0,0,1,0,0,0,1920,1080,0};
        result[0] = expected.Mask;
        result[expected.Field + 1] = expected.NativeValue;
        result[15] = expected.DetailMode;
        const std::uint64_t generation = mailbox.Generation();
        std::uint64_t ticket = 0;
        if (mailbox.TrySubmit(31, request, ticket) != NativeSubmitStatus::Accepted) {
            throw std::runtime_error("Graphics worker request was not accepted");
        }
        const HANDLE signals[]{mailbox.CompletionEvent(), mailbox.StopEvent()};
        if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
            throw std::runtime_error("Graphics worker completion failed: " + std::string(supervisor.FailureMessage()));
        }
        const auto proposal = mailbox.TakeCompletion();
        if (!proposal || proposal->EventId != 31 || proposal->Ticket != ticket || proposal->Generation != generation ||
            !std::equal(proposal->Values().begin(), proposal->Values().end(), result.begin(), result.end())) {
            throw std::runtime_error("Restricted graphics proposal identity or complete value mismatch");
        }
    }
};
}
