#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <span>
#include <thread>
#include "NumericMenuFixture.h"

/** @brief Exercises the real DLL's bounded callback exports from the entry thread and an explicitly foreign thread. */
class LiveRuntimeChecks final {
private:
    /** @brief Native-only bounded submission ABI; zero means accepted and only acceptance changes the ticket. */
    using Submit = unsigned (__stdcall*)(const char*, const char*, const double*, unsigned, std::uint64_t*);
    /** @brief Copies one native completion into caller-owned fixed storage without waiting. */
    using Take = BOOL (__stdcall*)(const char*, unsigned*, std::uint64_t*, std::uint64_t*, double*, unsigned, unsigned*);
    /** @brief Borrows an event for harness scheduling only; production menu callbacks must never wait. */
    using Notification = HANDLE (__stdcall*)(const char*);
public:
    /** @brief Failed/default activation must expose no callable live session even when opt-in exports exist. */
    static void RequireUnavailable() {
        const HMODULE runtime = GetModuleHandleW(L"HelenGameHook.dll");
        const auto submit = reinterpret_cast<Submit>(GetProcAddress(runtime, "HelenLiveSubmitA"));
        if (!submit) { return; }
        std::uint64_t ticket = 999;
        const double input = 3;
        if (submit("neutral.live", "scale.change", &input, 1, &ticket) != 2 || ticket != 999) {
            throw std::runtime_error("Failed activation left live callbacks published");
        }
    }
    /** @brief Requires real worker publication, bounded input refusals and exact completion correlation. */
    static void Run(float (__cdecl* probe)(), bool sessionIni, bool multipleMenus, NumericMenuFixture::Dispatch inlineEntry) {
        const HMODULE runtime = GetModuleHandleW(L"HelenGameHook.dll");
        const auto submit = reinterpret_cast<Submit>(GetProcAddress(runtime, "HelenLiveSubmitA"));
        const auto take = reinterpret_cast<Take>(GetProcAddress(runtime, "HelenLiveTakeA"));
        const auto notification = reinterpret_cast<Notification>(GetProcAddress(runtime, "HelenLiveCompletionEventA"));
        if (!submit || !take || !notification) { throw std::runtime_error("Real DLL live callback exports are missing"); }
        const auto menuDispatch = NumericMenuFixture::Verify(runtime, static_cast<double>(probe()), inlineEntry);
        if (NumericMenuFixture::Lifecycle(menuDispatch, "Helen_Status") != 0) { throw std::runtime_error("Real DLL menu was not initially idle"); }
        std::uint64_t ticket = 999;
        const double input = 3;
        if (submit("foreign", "scale.change", &input, 1, &ticket) != 4 || ticket != 999) {
            throw std::runtime_error("Real DLL accepted an unapproved profile");
        }
        const double invalid = 6;
        const double initialization[]{1, 10};
        if (submit("neutral.live", "unknown", &input, 1, &ticket) != 4 ||
            submit("neutral.live", "scale.change", &invalid, 1, &ticket) != 4 ||
            submit("neutral.live", "scale.change", nullptr, 1, &ticket) != 4 ||
            submit("neutral.live", "scale.change", &input, 65, &ticket) != 4 ||
            submit("neutral.live", "font.initialize", initialization, 2, &ticket) != 4 || ticket != 999) {
            throw std::runtime_error("Real DLL widened its bounded native callback contract");
        }
        unsigned foreignStatus = 0;
        std::thread foreign([&] { foreignStatus = submit("neutral.live", "scale.change", &input, 1, &ticket); });
        foreign.join();
        if (foreignStatus != 3 || ticket != 999) { throw std::runtime_error("Real DLL rebound callbacks to a foreign thread"); }
        const HANDLE signal = notification("neutral.live");
        if (!signal || submit("neutral.live", "scale.change", &input, 1, &ticket) != 0) {
            throw std::runtime_error("Real DLL did not accept its approved live event");
        }
        Complete(take, signal, "neutral.live", ticket, 9, std::array<double, 1>{4});
        if (sessionIni) {
            const double ini[]{1, 1};
            if (submit("neutral.live", "visual.change", ini, 2, &ticket) != 0) { throw std::runtime_error("Real DLL rejected its approved INI event"); }
            Complete(take, signal, "neutral.live", ticket, 17, std::array<double, 2>{1, 1});
        }
        const std::array<double, 7> states{0, 1, 2, 3, 4, 5, 3};
        const std::array<double, 7> fonts{5, 6, 7, 8, 9, 10, 8};
        const std::array<double, 7> scales{1, 1.5, 2, 4, 6, 8, 4};
        for (std::size_t index = 0; index < states.size(); ++index) {
            NumericMenuFixture::Submit(menuDispatch, "Helen_ChangeFont", states[index]);
            ++ticket;
            Complete(take, signal, "neutral.live", ticket, 23, std::array<double, 2>{fonts[index], scales[index]});
            if (NumericMenuFixture::Lifecycle(menuDispatch, "Helen_Status") != 2) { throw std::runtime_error("Real DLL menu did not acknowledge native application"); }
            if (static_cast<double>(probe()) != scales[index]) {
                throw std::runtime_error("Patched native hook did not observe completed persistent scalar publication");
            }
        }
        if (multipleMenus) {
            if (NumericMenuFixture::ReadOther(menuDispatch) != 1) { throw std::runtime_error("Second menu read leaked the first pack's scalar"); }
            const HANDLE otherSignal = notification("neutral.other");
            if (!otherSignal) { throw std::runtime_error("Second approved session was not activated"); }
            NumericMenuFixture::Submit(menuDispatch, "Helen_ChangeOther", 3);
            Complete(take, otherSignal, "neutral.other", 1, 9, std::array<double, 1>{6});
            if (NumericMenuFixture::ReadOther(menuDispatch) != 6 || probe() != 4) {
                throw std::runtime_error("Second menu event was misrouted or changed the first pack's scalar");
            }
        }
        if (NumericMenuFixture::Lifecycle(menuDispatch, "Helen_Close") != 3 ||
            NumericMenuFixture::Lifecycle(menuDispatch, "Helen_Status") != 3 || probe() != 4 ||
            (multipleMenus && NumericMenuFixture::ReadOther(menuDispatch) != 6)) {
            throw std::runtime_error("Real DLL menu cancellation changed committed state or lost its status");
        }
    }
private:
    /** @brief Waits exclusively in the fixture and verifies the exact native request identity and result shape. */
    static void Complete(Take take, HANDLE signal, const char* profile, std::uint64_t expectedTicket, unsigned expectedEvent, std::span<const double> expected) {
        if (WaitForSingleObject(signal, 5000) != WAIT_OBJECT_0) { throw std::runtime_error("Real DLL completion failed"); }
        unsigned event = 0, count = 0;
        std::uint64_t ticket = 0, generation = 0;
        std::array<double, 64> values{};
        if (take(profile, &event, &ticket, &generation, values.data(), 1, &count) ||
            event != 0 || ticket != 0 || generation != 0 || count != 0) {
            throw std::runtime_error("Real DLL consumed a completion into an undersized buffer");
        }
        if (!take(profile, &event, &ticket, &generation, values.data(), 64, &count) ||
            event != expectedEvent || ticket != expectedTicket || generation != 1 || count != expected.size()) {
            throw std::runtime_error("Real DLL completion does not match its native request");
        }
        for (std::size_t index = 0; index < expected.size(); ++index) {
            if (values[index] != expected[index]) { throw std::runtime_error("Real DLL completion contains an unexpected numeric result"); }
        }
    }
};
