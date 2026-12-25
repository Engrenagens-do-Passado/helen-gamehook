#include <HelenHook/CommandExecutor.h>
#include <HelenHook/CommandDispatcher.h>
#include <HelenHook/RuntimeValueStore.h>
#include <array>
#include <stdexcept>

namespace {
/** @brief Keeps contract assertions active in Release builds and reports their exact failure to the console runner. */
void Require(bool condition,const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Builds a generic read/map/publish command with no game service or filesystem dependency. */
helen::CommandDefinition Mapping(const std::string& id) {
    helen::CommandDefinition command;
    command.Id=id;
    helen::CommandStepDefinition read;
    read.Kind="read-config-int"; read.ConfigKey="selection"; read.ValueName="input";
    helen::CommandStepDefinition map;
    map.Kind="map-int-to-double"; map.InputValueName="input"; map.OutputValueName="output";
    map.Mappings={{.Match=0,.Value=1},{.Match=1,.Value=1.5},{.Match=2,.Value=2},{.Match=3,.Value=4},{.Match=4,.Value=6},{.Match=5,.Value=8}};
    helen::CommandStepDefinition publish;
    publish.Kind="set-live-double"; publish.Target="scale"; publish.ValueName="output";
    command.Steps={read,map,publish}; return command;
}
/** @brief Declares a named nested call so recursion, unresolved targets and successful chaining use the same primitive. */
helen::CommandDefinition Nested(const std::string& id,const std::string& target) {
    helen::CommandDefinition command;
    command.Id=id;
    helen::CommandStepDefinition step;
    step.Kind="run-command"; step.CommandId=target;
    command.Steps.push_back(step); return command;
}
}
/** @brief Preserves generic mapping, rollback and recursion coverage while explicitly rejecting all retired game-specific primitives. */
void RunGenericCommandExecutorTests() {
    helen::CommandDispatcher dispatcher;
    dispatcher.RegisterConfigInt("selection",0);
    helen::RuntimeValueStore values;
    helen::RuntimeSlotDefinition slot;
    slot.Id="scale"; slot.Type="float32"; slot.InitialValue=3;
    Require(values.RegisterSlot(slot),"Generic command fixture slot registration failed");
    helen::CommandExecutor executor(dispatcher,values);
    Require(executor.RegisterCommand(Mapping("map")),"Generic mapping registration failed");
    Require(!executor.RegisterCommand(Mapping("map")),"Duplicate command replaced its registered definition");
    Require(!executor.RegisterCommand(Mapping("")),"Empty command identity was accepted");
    const std::array<double,6> expected{1,1.5,2,4,6,8};
    for (std::size_t state=0; state<expected.size(); ++state) {
        Require(dispatcher.TrySetInt("selection",static_cast<int>(state)),"Generic selection seed failed");
        Require(executor.RunCommand("map") && values.TryGetDouble("scale")==expected[state],"Generic mapping changed its declared result");
    }
    Require(dispatcher.TrySetInt("selection",6),"Unmapped selection seed failed");
    Require(!executor.RunCommand("map") && values.TryGetDouble("scale")==8,"Unmapped input changed published state");
    Require(dispatcher.TrySetInt("selection",0),"Rollback selection seed failed");
    auto broken=Mapping("broken");
    helen::CommandStepDefinition missing;
    missing.Kind="set-live-double"; missing.Target="missing"; missing.ValueName="output";
    broken.Steps.push_back(missing);
    Require(executor.RegisterCommand(broken) && !executor.RunCommand("broken"),"Failing multi-step command succeeded");
    Require(values.TryGetDouble("scale")==8,"Failed command did not restore its prior runtime value");
    Require(executor.RegisterCommand(Nested("loop-a","loop-b")) && executor.RegisterCommand(Nested("loop-b","loop-a")),"Recursion fixture registration failed");
    Require(!executor.RunCommand("loop-a") && !executor.RunCommand("absent"),"Recursive or absent command succeeded");
    Require(executor.RegisterCommand(Nested("nested","map")) && executor.RunCommand("nested") && values.TryGetDouble("scale")==1,"Generic nested command failed");
    for (const char* kind : {"load-batman-graphics-draft-into-config","load-batman-subtitle-size-into-config","apply-batman-graphics-config",
        "apply-batman-subtitle-size-config","sync-batman-graphics-detail-level","sync-batman-graphics-detail-preset","set-batman-graphics-resolution-mode"}) {
        auto retired=Mapping(kind);
        helen::CommandStepDefinition operation;
        operation.Kind=kind; retired.Steps.push_back(operation);
        Require(values.SetDouble("scale",3) && executor.RegisterCommand(retired),"Retired-operation fixture setup failed");
        Require(!executor.RunCommand(kind) && values.TryGetDouble("scale")==3,"Retired operation succeeded or leaked earlier mutations");
    }
}
