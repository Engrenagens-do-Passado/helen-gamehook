#include "X86RenderingFlush.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
X86RenderingFlush::X86RenderingFlush(MainImageCodeBinding entry, MainImageThreadBinding engineThread)
    : Entry(std::move(entry)), EngineThread(std::move(engineThread)), Owner(std::this_thread::get_id()) {
#if !defined(_M_IX86)
    throw std::runtime_error("Rendering flush ABI requires an x86 host");
#endif
}
void X86RenderingFlush::Flush() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Rendering flush requires its owner thread"); }
#if defined(_M_IX86)
    /** @brief Approved rendering barrier accepts no parameters and returns no success value. */
    using FlushRendering = void(__cdecl*)();
    const std::uintptr_t address = Entry.Resolve();
    EngineThread.Require();
    reinterpret_cast<FlushRendering>(address)();
    EngineThread.Require();
#else
    throw std::runtime_error("Rendering flush ABI requires an x86 host");
#endif
}
}
