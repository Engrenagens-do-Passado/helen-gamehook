# Build the same interpreter and event validation tests used on Windows.
# Pass a writable build directory and an existing QuickJS-NG source checkout.
ifndef BUILD
$(error Set BUILD to the absolute path of a dedicated build directory)
endif
ifndef QJS
$(error Set QJS to the absolute path of the QuickJS-NG source tree)
endif
runtime := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
evaluation := $(runtime)../HelenScriptEngineEvaluation
proof := $(runtime)../HelenSandboxProof
CPPFLAGS += -I$(runtime) -I$(evaluation) -I$(proof) -isystem $(QJS) -MMD -MP
CXXFLAGS += -O2 -std=c++20 -Wall -Wextra -Werror -pthread
CFLAGS += -O2 -std=gnu11 -D_GNU_SOURCE
LDLIBS += -lm -ldl -pthread
qjs_objects := $(addprefix $(BUILD)/,quickjs.o dtoa.o libunicode.o libregexp.o)
engine_objects := $(qjs_objects) $(BUILD)/LiveScriptEngine.o $(BUILD)/ScriptDiagnostic.o

.PHONY: worker test
worker: $(BUILD)/HelenLiveWorker

test: $(BUILD)/LiveScriptEngineTests
	$<

$(BUILD):
	mkdir -p "$@"

$(BUILD)/%.o: $(QJS)/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(runtime)%.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/ScriptDiagnostic.o: $(evaluation)/ScriptDiagnostic.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/LiveScriptEngineTests: $(engine_objects) $(BUILD)/LiveScriptEngineTests.o
	$(CXX) -static $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/AsylumPolicyTests.o: $(runtime)../../games/HelenBatmanAA/scripts/AsylumPolicyTests.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/AsylumPolicyTests: $(engine_objects) $(BUILD)/AsylumPolicyTests.o
	$(CXX) -static $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/HelenLiveWorker: $(engine_objects) $(BUILD)/LiveControlCodec.o $(BUILD)/LiveEventCodec.o $(BUILD)/ProtonWorker.o
	$(CXX) -static $(LDFLAGS) $^ $(LDLIBS) -o $@

-include $(wildcard $(BUILD)/*.d)
