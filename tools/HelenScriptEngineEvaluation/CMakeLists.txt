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
