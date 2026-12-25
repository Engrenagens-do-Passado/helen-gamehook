#pragma once
#include "MainImageCodeBinding.h"
#include "MainImageThreadBinding.h"
#include <thread>

namespace helen::script {
/** @brief Native-only fixed-ABI rendering barrier; the enclosing recipe establishes engine state and actual game-thread authority. */
class X86RenderingFlush final {
private:
    /** @brief Approved no-argument cdecl entry, validated again immediately before each call. */
    const MainImageCodeBinding Entry;
    /** @brief Required pack-declared engine initialization/thread authority, checked independently of the adapter's construction thread. */
    const MainImageThreadBinding EngineThread;
    /** @brief Only the construction thread may invoke this binding; engine authority is checked at invocation, after engine initialization. */
    const std::thread::id Owner;
public:
    /** @brief Stores declared authority without reading uninitialized engine slots or invoking code; explicitly rejects non-x86 hosts. */
    X86RenderingFlush(MainImageCodeBinding entry, MainImageThreadBinding engineThread);
    /** @brief Executes one synchronous flush after thread/code checks and rechecks engine authority afterward; provides no Apply acknowledgment or retry. */
    void Flush() const;
};
}
