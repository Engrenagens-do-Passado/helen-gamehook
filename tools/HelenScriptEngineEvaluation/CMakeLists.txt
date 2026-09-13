cmake_minimum_required(VERSION 3.21)
project(HelenScriptEngineEvaluation LANGUAGES C CXX)
if(NOT DEFINED QJS_SOURCE_ROOT)
    message(FATAL_ERROR "QJS_SOURCE_ROOT must identify the verified upstream checkout")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Static engine" FORCE)
set(QJS_BUILD_LIBC OFF CACHE BOOL "No operating-system modules" FORCE)
set(QJS_ENABLE_INSTALL OFF CACHE BOOL "Evaluation only" FORCE)
add_subdirectory("${QJS_SOURCE_ROOT}" quickjs EXCLUDE_FROM_ALL)
add_executable(HelenScriptEngineEvaluation EngineEvaluation.cpp ScriptCapabilityClient.cpp ScriptSourceEnvelope.cpp ReadyEventDispatcher.cpp ScriptDiagnostic.cpp)
target_compile_features(HelenScriptEngineEvaluation PRIVATE cxx_std_20)
target_compile_definitions(HelenScriptEngineEvaluation PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenScriptEngineEvaluation PRIVATE /W4 /WX)
target_link_options(HelenScriptEngineEvaluation PRIVATE /STACK:8388608)
target_link_libraries(HelenScriptEngineEvaluation PRIVATE qjs)

add_executable(HelenSandboxWorker EngineEvaluation.cpp ScriptCapabilityClient.cpp ScriptSourceEnvelope.cpp ReadyEventDispatcher.cpp ScriptDiagnostic.cpp)
target_compile_features(HelenSandboxWorker PRIVATE cxx_std_20)
target_compile_definitions(HelenSandboxWorker PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenSandboxWorker PRIVATE /W4 /WX)
target_link_options(HelenSandboxWorker PRIVATE /STACK:8388608)
target_link_libraries(HelenSandboxWorker PRIVATE qjs)

set(PROOF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../HelenSandboxProof")
add_library(HelenEvaluationTransport STATIC
    "${PROOF_ROOT}/WorkerTokenPolicy.cpp"
    "${PROOF_ROOT}/WorkerBridgeClient.cpp"
    "${PROOF_ROOT}/PipeIo.cpp"
    "${PROOF_ROOT}/PipeOperation.cpp"
    "${PROOF_ROOT}/PipeCompletion.cpp"
    "${PROOF_ROOT}/PipeOperationQueue.cpp"
    "${PROOF_ROOT}/BridgeCodec.cpp")
target_sources(HelenEvaluationTransport PRIVATE "${PROOF_ROOT}/ScriptCompletionCodec.cpp")
target_compile_features(HelenEvaluationTransport PUBLIC cxx_std_20)
target_compile_definitions(HelenEvaluationTransport PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _WIN32_WINNT=0x0A00)
target_compile_options(HelenEvaluationTransport PRIVATE /W4 /WX)
target_include_directories(HelenEvaluationTransport PUBLIC "${PROOF_ROOT}")
target_link_libraries(HelenEvaluationTransport PUBLIC advapi32)
target_link_libraries(HelenScriptEngineEvaluation PRIVATE HelenEvaluationTransport)
target_link_libraries(HelenSandboxWorker PRIVATE HelenEvaluationTransport)
add_executable(HelenRestrictedEngineEvaluation RestrictedEvaluation.cpp ScriptSourceEnvelope.cpp SuppliedScriptSource.cpp
    "${PROOF_ROOT}/AppContainerProfile.cpp"
    "${PROOF_ROOT}/WorkerProcess.cpp"
    "${PROOF_ROOT}/RestrictedWorkerLauncher.cpp"
    "${PROOF_ROOT}/ScopedFileGrant.cpp"
    "${PROOF_ROOT}/ProcessAttributes.cpp"
    "${PROOF_ROOT}/WorkerCreation.cpp"
    "${PROOF_ROOT}/FixtureJournal.cpp"
    "${PROOF_ROOT}/LocalCapabilityPipe.cpp"
    "${PROOF_ROOT}/WorkerSession.cpp"
    "${PROOF_ROOT}/ProofCapabilityService.cpp")
target_compile_features(HelenRestrictedEngineEvaluation PRIVATE cxx_std_20)
target_compile_definitions(HelenRestrictedEngineEvaluation PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _WIN32_WINNT=0x0A00)
target_compile_options(HelenRestrictedEngineEvaluation PRIVATE /W4 /WX)
target_include_directories(HelenRestrictedEngineEvaluation PRIVATE "${PROOF_ROOT}")
target_link_libraries(HelenRestrictedEngineEvaluation PRIVATE advapi32 userenv bcrypt HelenEvaluationTransport)
add_dependencies(HelenRestrictedEngineEvaluation HelenSandboxWorker)

add_executable(HelenSourceEnvelopeTests SourceEnvelopeTests.cpp ScriptSourceEnvelope.cpp ScriptCapabilityClient.cpp SuppliedScriptSource.cpp)
target_compile_features(HelenSourceEnvelopeTests PRIVATE cxx_std_20)
target_compile_definitions(HelenSourceEnvelopeTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenSourceEnvelopeTests PRIVATE /W4 /WX)
target_link_libraries(HelenSourceEnvelopeTests PRIVATE HelenEvaluationTransport)

add_executable(HelenReadyEventTests ReadyEventTests.cpp ReadyEventDispatcher.cpp)
target_compile_features(HelenReadyEventTests PRIVATE cxx_std_20)
target_compile_definitions(HelenReadyEventTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenReadyEventTests PRIVATE /W4 /WX)
target_link_libraries(HelenReadyEventTests PRIVATE qjs)

add_executable(HelenScriptDiagnosticTests ScriptDiagnosticTests.cpp ScriptDiagnostic.cpp)
target_compile_features(HelenScriptDiagnosticTests PRIVATE cxx_std_20)
target_compile_definitions(HelenScriptDiagnosticTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenScriptDiagnosticTests PRIVATE /W4 /WX)
target_link_libraries(HelenScriptDiagnosticTests PRIVATE qjs)

add_executable(HelenScriptCompletionTests ScriptCompletionTests.cpp)
target_compile_features(HelenScriptCompletionTests PRIVATE cxx_std_20)
target_compile_options(HelenScriptCompletionTests PRIVATE /W4 /WX)
target_link_libraries(HelenScriptCompletionTests PRIVATE HelenEvaluationTransport)

add_executable(HelenStartupScalarTests
    "../../tests/HelenRuntime.Tests/StartupScalarCommitTests.cpp"
    "../../HelenRuntime/StartupScalarCommit.cpp"
    "../../HelenRuntime/RuntimeValueStore.cpp")
target_compile_features(HelenStartupScalarTests PRIVATE cxx_std_20)
target_compile_definitions(HelenStartupScalarTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenStartupScalarTests PRIVATE /W4 /WX)
target_include_directories(HelenStartupScalarTests PRIVATE "../../include")

add_library(HelenStartupScalarEngine STATIC
    "../HelenScriptRuntime/StartupScalarEngine.cpp"
    ReadyEventDispatcher.cpp ScriptDiagnostic.cpp ScriptSourceEnvelope.cpp)
target_compile_features(HelenStartupScalarEngine PUBLIC cxx_std_20)
target_compile_definitions(HelenStartupScalarEngine PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenStartupScalarEngine PRIVATE /W4 /WX)
target_include_directories(HelenStartupScalarEngine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${PROOF_ROOT}")
target_link_libraries(HelenStartupScalarEngine PUBLIC qjs)
add_executable(HelenStartupScalarEngineTests "../HelenScriptRuntime/StartupScalarEngineTests.cpp")
target_compile_options(HelenStartupScalarEngineTests PRIVATE /W4 /WX)
target_link_options(HelenStartupScalarEngineTests PRIVATE /STACK:8388608)
target_link_libraries(HelenStartupScalarEngineTests PRIVATE HelenStartupScalarEngine)

add_library(HelenScalarSessionCodec STATIC "../HelenScriptRuntime/ScalarSessionCodec.cpp")
target_compile_features(HelenScalarSessionCodec PUBLIC cxx_std_20)
target_compile_options(HelenScalarSessionCodec PRIVATE /W4 /WX)
add_executable(HelenScalarSessionCodecTests "../HelenScriptRuntime/ScalarSessionCodecTests.cpp")
target_compile_definitions(HelenScalarSessionCodecTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenScalarSessionCodecTests PRIVATE /W4 /WX)
target_link_libraries(HelenScalarSessionCodecTests PRIVATE HelenScalarSessionCodec)

add_executable(HelenStartupScalarWorker "../HelenScriptRuntime/ScalarWorkerMain.cpp" "../HelenScriptRuntime/ScalarSessionClient.cpp")
set_target_properties(HelenStartupScalarWorker PROPERTIES OUTPUT_NAME HelenSandboxWorker RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/scalar")
target_link_libraries(HelenStartupScalarWorker PRIVATE HelenStartupScalarEngine HelenScalarSessionCodec HelenEvaluationTransport)
target_include_directories(HelenStartupScalarWorker PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(HelenStartupScalarWorker PRIVATE /W4 /WX)
target_link_options(HelenStartupScalarWorker PRIVATE /STACK:8388608)

add_executable(HelenScalarSessionIntegrationTests
    "../HelenScriptRuntime/PreparedWorkerLauncher.cpp"
    "../HelenScriptRuntime/PreparedScalarHost.cpp"
    "../HelenScriptRuntime/ScalarHostSession.cpp"
    "../HelenScriptRuntime/ScalarSessionIntegrationTests.cpp"
    "../../HelenRuntime/StartupScalarCommit.cpp" "../../HelenRuntime/RuntimeValueStore.cpp"
    ScriptSourceEnvelope.cpp
    "${PROOF_ROOT}/AppContainerProfile.cpp" "${PROOF_ROOT}/WorkerProcess.cpp"
    "${PROOF_ROOT}/RestrictedWorkerLauncher.cpp" "${PROOF_ROOT}/ScopedFileGrant.cpp"
    "${PROOF_ROOT}/ProcessAttributes.cpp" "${PROOF_ROOT}/WorkerCreation.cpp"
    "${PROOF_ROOT}/FixtureJournal.cpp" "${PROOF_ROOT}/LocalCapabilityPipe.cpp"
    "${PROOF_ROOT}/WorkerSession.cpp" "${PROOF_ROOT}/ProofCapabilityService.cpp")
set_target_properties(HelenScalarSessionIntegrationTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/scalar")
target_include_directories(HelenScalarSessionIntegrationTests PRIVATE "../../include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(HelenScalarSessionIntegrationTests PRIVATE /W4 /WX)
target_link_libraries(HelenScalarSessionIntegrationTests PRIVATE HelenEvaluationTransport HelenScalarSessionCodec userenv bcrypt)
add_dependencies(HelenScalarSessionIntegrationTests HelenStartupScalarWorker)

add_library(HelenPinnedWorkerImage STATIC "../HelenScriptRuntime/PinnedWorkerImage.cpp")
target_compile_features(HelenPinnedWorkerImage PUBLIC cxx_std_20)
target_compile_definitions(HelenPinnedWorkerImage PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
target_compile_options(HelenPinnedWorkerImage PRIVATE /W4 /WX)
target_include_directories(HelenPinnedWorkerImage PUBLIC "${PROOF_ROOT}")
target_link_libraries(HelenPinnedWorkerImage PUBLIC bcrypt)
add_executable(HelenPinnedWorkerImageTests "../HelenScriptRuntime/PinnedWorkerImageTests.cpp")
target_compile_options(HelenPinnedWorkerImageTests PRIVATE /W4 /WX)
target_link_libraries(HelenPinnedWorkerImageTests PRIVATE HelenPinnedWorkerImage)
target_link_libraries(HelenScalarSessionIntegrationTests PRIVATE HelenPinnedWorkerImage)

add_executable(HelenNonzeroScalarWorker
    "../HelenScriptRuntime/bootstrap-tests/NonzeroScalarWorker.cpp"
    "../HelenScriptRuntime/ScalarSessionClient.cpp" ScriptSourceEnvelope.cpp)
target_include_directories(HelenNonzeroScalarWorker PRIVATE "../HelenScriptRuntime" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(HelenNonzeroScalarWorker PRIVATE /W4 /WX)
target_link_libraries(HelenNonzeroScalarWorker PRIVATE HelenScalarSessionCodec HelenEvaluationTransport)

add_executable(HelenStartupScriptPackTests
    "../../tests/HelenRuntime.Tests/StartupScriptPackTests.cpp"
    "../../HelenRuntime/PackAssetResolver.cpp"
    "../../HelenRuntime/PackRepository.cpp" "../../HelenRuntime/ActivePackSetBuilder.cpp"
    "../../HelenRuntime/JsonParser.cpp" "../../HelenRuntime/JsonValue.cpp" "../../HelenRuntime/Log.cpp")
target_compile_features(HelenStartupScriptPackTests PRIVATE cxx_std_20)
target_compile_definitions(HelenStartupScriptPackTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenStartupScriptPackTests PRIVATE /W4 /WX)
target_include_directories(HelenStartupScriptPackTests PRIVATE "../../include")

add_executable(HelenStartupScriptProfileTests
    "../../tests/HelenRuntime.Tests/StartupScriptProfileTests.cpp"
    "../../HelenRuntime/StartupScriptProfile.cpp" "../../HelenRuntime/JsonParser.cpp" "../../HelenRuntime/JsonValue.cpp")
target_compile_features(HelenStartupScriptProfileTests PRIVATE cxx_std_20)
target_compile_definitions(HelenStartupScriptProfileTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenStartupScriptProfileTests PRIVATE /W4 /WX)
target_include_directories(HelenStartupScriptProfileTests PRIVATE "../../include")
