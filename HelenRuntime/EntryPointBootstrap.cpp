#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/MemoryPatch.h>
#include <psapi.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace helen {
static_assert(sizeof(void*) == 4, "The entry handoff requires x86 register preservation");
std::atomic<EntryPointBootstrap::State> EntryPointBootstrap::Phase{State::Idle};
MemoryPatch EntryPointBootstrap::Patch;
void* EntryPointBootstrap::EntryAddress = nullptr;
EntryPointBootstrap::InitializeCallback EntryPointBootstrap::Initialize = nullptr;
DWORD EntryPointBootstrap::InitializationThread = 0;

void* EntryPointBootstrap::FindEntry() {
    const HMODULE image = GetModuleHandleW(nullptr);
    MODULEINFO info{};
    if (!image || !K32GetModuleInformation(GetCurrentProcess(), image, &info, sizeof(info)) || info.SizeOfImage < sizeof(IMAGE_NT_HEADERS32)) {
        throw std::runtime_error("Primary executable image is unavailable");
    }
    const auto* base = reinterpret_cast<const unsigned char*>(image);
    IMAGE_DOS_HEADER dos{};
    std::memcpy(&dos, base, sizeof(dos));
    if (dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < 0 ||
        static_cast<std::size_t>(dos.e_lfanew) > info.SizeOfImage - sizeof(IMAGE_NT_HEADERS32)) {
        throw std::runtime_error("Primary executable DOS header is invalid");
    }
    IMAGE_NT_HEADERS32 headers{};
    std::memcpy(&headers, base + dos.e_lfanew, sizeof(headers));
    if (headers.Signature != IMAGE_NT_SIGNATURE || headers.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        headers.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC || headers.OptionalHeader.AddressOfEntryPoint == 0 ||
        headers.OptionalHeader.AddressOfEntryPoint > info.SizeOfImage - 5) {
        throw std::runtime_error("Primary executable has no valid x86 entry point");
    }
    void* entry = reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(image) + headers.OptionalHeader.AddressOfEntryPoint);
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(entry, &region, sizeof(region)) || region.AllocationBase != image || region.State != MEM_COMMIT ||
        region.Type != MEM_IMAGE || (region.Protect & PAGE_GUARD) != 0 ||
        (region.Protect != PAGE_EXECUTE_READ && region.Protect != PAGE_EXECUTE_READWRITE && region.Protect != PAGE_EXECUTE_WRITECOPY) ||
        reinterpret_cast<std::uintptr_t>(entry) - reinterpret_cast<std::uintptr_t>(region.BaseAddress) + 5 > region.RegionSize) {
        throw std::runtime_error("Executable entry span is not readable executable image memory");
    }
    return entry;
}

bool EntryPointBootstrap::Arm(InitializeCallback initialize, const void* staticAttachReserved) noexcept {
    if (!initialize || !staticAttachReserved || !IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE)) { return false; }
    State expected = State::Idle;
    if (!Phase.compare_exchange_strong(expected, State::Failed)) { return false; }
    try {
        HMODULE pinned = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                reinterpret_cast<LPCWSTR>(&EntryThunk), &pinned) ||
            !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                reinterpret_cast<LPCWSTR>(initialize), &pinned)) {
            throw std::runtime_error("Entry handoff dependencies could not be pinned");
        }
        EntryAddress = FindEntry();
        Initialize = initialize;
        InitializationThread = GetCurrentThreadId();
        std::array<std::uint8_t, 5> branch{0xE9};
        const std::uint32_t displacement = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&EntryThunk)) -
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(EntryAddress)) - 5;
        std::memcpy(branch.data() + 1, &displacement, sizeof(displacement));
        if (!Patch.Apply(EntryAddress, branch.data(), branch.size()).Completed) {
            if (Patch.HasOwnership() && !Patch.Restore().Completed) { AbortUnsafePatch(); }
            return false;
        }
        Phase.store(State::Armed);
        return true;
    } catch (...) {
        if (Patch.HasOwnership() && !Patch.Restore().Completed) { AbortUnsafePatch(); }
        return false;
    }
}

bool EntryPointBootstrap::HasSucceeded() noexcept { return Phase.load() == State::Succeeded; }
bool EntryPointBootstrap::IsInitializingOnCurrentThread() noexcept {
    return Phase.load() == State::Running && InitializationThread == GetCurrentThreadId();
}

void __cdecl EntryPointBootstrap::Run() noexcept {
    if (Phase.exchange(State::Running) != State::Armed || InitializationThread != GetCurrentThreadId() || !Patch.Restore().Completed) { AbortUnsafePatch(); }
    Phase.store(Initialize() ? State::Succeeded : State::Failed);
}

__declspec(naked) void EntryPointBootstrap::EntryThunk() {
    __asm {
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, -16
        fxsave [esp]
        call Run
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        jmp dword ptr [EntryAddress]
    }
}
}
