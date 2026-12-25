#include <HelenHook/BuildRuntimeCoordinator.h>
#include <HelenHook/CommandDispatcher.h>
#include <HelenHook/CommandExecutor.h>
#include <HelenHook/RuntimeValueStore.h>
#include <stdexcept>

/** @brief Missing dynamic-provider ownership must reject construction before startup commands or carrier writes become possible. */
void RunGenericProviderAdmissionTests() {
    helen::CommandDispatcher dispatcher;
    helen::RuntimeValueStore values;
    helen::CommandExecutor executor(dispatcher,values);
    int carrier=4700;
    helen::MemoryStateObserverDefinition observer;
    observer.Id="missing-provider";
    observer.ScanStartAddress=reinterpret_cast<std::uintptr_t>(&carrier);
    observer.ScanEndAddress=observer.ScanStartAddress+sizeof(carrier);
    observer.ScanStride=4; observer.PollIntervalMs=1000;
    observer.DynamicResponseProviderId="fixture.provider";
    observer.DynamicResponseRequestValues={4700};
    observer.DynamicResponseMinimumValue=1; observer.DynamicResponseMaximumValue=10;
    bool rejected=false;
    try { helen::BuildRuntimeCoordinator coordinator({}, {observer},dispatcher,executor); }
    catch (const std::invalid_argument&) { rejected=true; }
    if (!rejected || carrier!=4700) { throw std::runtime_error("Missing dynamic provider was admitted or modified its carrier"); }
    helen::BuildRuntimeCoordinator empty({}, {},dispatcher,executor);
    if (!empty.Start()) { throw std::runtime_error("An observer-free generic coordinator now requires a provider"); }
    empty.Stop();
}
