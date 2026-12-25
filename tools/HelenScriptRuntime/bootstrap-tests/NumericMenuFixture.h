#pragma once
#include <windows.h>
#include <array>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <thread>

/** @brief Neutral engine-side vtable and byte records exercising the real DLL's generic callback ABI. */
class NumericMenuFixture final {
public:
    /** @brief Exact x86 diversion ABI, with EDX ignored and original handler in ECX. */
    using Dispatch = void (__fastcall*)(void*, void*, void*, const char*, const void*, unsigned);
    /** @brief Number of calls observed by the intended original method, never incremented for owned names. */
    unsigned Calls = 0;
    /** @brief Last forwarded movie pointer, retained without dereferencing it. */
    void* Movie = nullptr;
    /** @brief Last forwarded name pointer, preserving identity rather than copying or rewriting text. */
    const char* Name = nullptr;
    /** @brief Last forwarded argument pointer, whose record shape belongs to the stock handler. */
    const void* Arguments = nullptr;
    /** @brief Last forwarded count, including values larger than the owned numeric dispatch budget. */
    unsigned Count = 0;
    /** @brief Slot zero deliberately fails so the test detects a hardcoded or off-by-one stock method index. */
    virtual void WrongSlot(void*, const char*, const void*, unsigned) { throw std::runtime_error("Generic dispatcher chose the wrong original vtable slot"); }
    /** @brief Slot one records exact original ABI arguments without inspecting unowned record storage. */
    virtual void Stock(void* movie, const char* name, const void* arguments, unsigned count) {
        ++Calls; Movie = movie; Name = name; Arguments = arguments; Count = count;
    }
    /** @brief Resolves the real export and checks immediate reads, unchanged stock forwarding and invalid owned-call refusal. */
    static Dispatch Verify(HMODULE runtime, double expectedScale, Dispatch inlineEntry) {
        const auto exported = reinterpret_cast<Dispatch>(GetProcAddress(runtime, "HelenMenuDispatch"));
        if (!exported) { throw std::runtime_error("Real DLL generic menu dispatch export is missing"); }
        const Dispatch dispatch = inlineEntry ? inlineEntry : exported;
        NumericMenuFixture handler;
        std::array<std::byte, 48> movie;
        movie.fill(std::byte{0x5A});
        movie[32] = std::byte{0};
        dispatch(&handler, nullptr, movie.data(), "Helen_ReadScale", nullptr, 0);
        double value;
        std::memcpy(&value, movie.data() + 36, 8);
        if (movie[32] != std::byte{3} || value != expectedScale || handler.Calls != 0) {
            throw std::runtime_error("Generic menu export did not read the initialized native scalar");
        }
        for (unsigned index = 0; index < movie.size(); ++index) {
            if (index != 32 && (index < 36 || index >= 44) && movie[index] != std::byte{0x5A}) {
                throw std::runtime_error("Generic menu export changed opaque movie storage");
            }
        }
        const char* name = "Stock_Menu";
        const unsigned argument = 123;
        dispatch(&handler, nullptr, movie.data(), name, &argument, 1000);
        if (handler.Calls != 1 || handler.Movie != movie.data() || handler.Name != name ||
            handler.Arguments != &argument || handler.Count != 1000) {
            throw std::runtime_error("Generic menu export altered or dropped an unowned callback");
        }
        movie[32] = std::byte{4};
        const auto managed = movie;
        dispatch(&handler, nullptr, movie.data(), "Helen_ReadScale", nullptr, 0);
        if (movie != managed || handler.Calls != 1) { throw std::runtime_error("Generic menu export overwrote a managed result or forwarded an owned failure"); }
        movie[32] = std::byte{0};
        const auto before = movie;
        std::thread foreign([&] { dispatch(&handler, nullptr, movie.data(), "Helen_ReadScale", nullptr, 0); });
        foreign.join();
        if (movie != before || handler.Calls != 1) { throw std::runtime_error("Generic menu export accepted a foreign-thread callback"); }
        return dispatch;
    }
    /** @brief Submits an actual numeric state record and requires an encoded native Accepted result, not a completed worker reply. */
    static void Submit(Dispatch dispatch, const char* name, double state) {
        NumericMenuFixture handler;
        std::array<std::byte, 48> movie{};
        std::array<std::byte, 16> argument{};
        argument[0] = std::byte{3};
        std::memcpy(argument.data() + 8, &state, 8);
        dispatch(&handler, nullptr, movie.data(), name, argument.data(), 1);
        double status;
        std::memcpy(&status, movie.data() + 36, 8);
        if (movie[32] != std::byte{3} || status != 0 || handler.Calls != 0) {
            throw std::runtime_error("Generic menu export failed to submit the approved persistent event");
        }
    }
    /** @brief Calls a zero-argument native lifecycle binding through the same installed diversion as menu values. */
    static double Lifecycle(Dispatch dispatch, const char* name) {
        NumericMenuFixture handler;
        std::array<std::byte, 48> movie{};
        dispatch(&handler, nullptr, movie.data(), name, nullptr, 0);
        double value;
        std::memcpy(&value, movie.data() + 36, 8);
        if (movie[32] != std::byte{3} || handler.Calls != 0) { throw std::runtime_error("Menu lifetime callback was not independently routed"); }
        return value;
    }
    /** @brief Reads a separately owned callback to detect registry misrouting between two simultaneously active pack sessions. */
    static double ReadOther(Dispatch dispatch) {
        NumericMenuFixture handler;
        std::array<std::byte, 48> movie{};
        dispatch(&handler, nullptr, movie.data(), "Helen_ReadOther", nullptr, 0);
        double value;
        std::memcpy(&value, movie.data() + 36, 8);
        if (movie[32] != std::byte{3} || handler.Calls != 0) { throw std::runtime_error("Second menu owner was not independently routed"); }
        return value;
    }
};
