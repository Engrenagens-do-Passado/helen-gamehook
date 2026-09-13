cmake_minimum_required(VERSION 3.21)
project(HelenEntryBootstrapTests LANGUAGES CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Entry bootstrap tests require Windows x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
add_library(HelenEntryBootstrapFixture SHARED BootstrapFixture.cpp
    "../../../HelenRuntime/EntryPointBootstrap.cpp" "../../../HelenRuntime/MemoryPatch.cpp")
target_compile_features(HelenEntryBootstrapFixture PRIVATE cxx_std_20)
target_compile_definitions(HelenEntryBootstrapFixture PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(HelenEntryBootstrapFixture PRIVATE /W4 /WX)
target_include_directories(HelenEntryBootstrapFixture PRIVATE "../../../include" "../../HelenSandboxProof")
add_executable(HelenEntryBootstrapHost BootstrapHost.cpp)
target_compile_options(HelenEntryBootstrapHost PRIVATE /W4 /WX)
target_link_libraries(HelenEntryBootstrapHost PRIVATE HelenEntryBootstrapFixture)

add_library(HelenEntryBootstrapFailureFixture SHARED BootstrapFixture.cpp
    "../../../HelenRuntime/EntryPointBootstrap.cpp" "../../../HelenRuntime/MemoryPatch.cpp")
target_compile_features(HelenEntryBootstrapFailureFixture PRIVATE cxx_std_20)
target_compile_definitions(HelenEntryBootstrapFailureFixture PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX BOOTSTRAP_EXPECT_FAILURE)
target_compile_options(HelenEntryBootstrapFailureFixture PRIVATE /W4 /WX)
target_include_directories(HelenEntryBootstrapFailureFixture PRIVATE "../../../include" "../../HelenSandboxProof")
add_executable(HelenEntryBootstrapFailureHost BootstrapHost.cpp)
target_compile_options(HelenEntryBootstrapFailureHost PRIVATE /W4 /WX)
target_link_libraries(HelenEntryBootstrapFailureHost PRIVATE HelenEntryBootstrapFailureFixture)
add_executable(HelenDynamicBootstrapHost DynamicBootstrapHost.cpp)
target_compile_options(HelenDynamicBootstrapHost PRIVATE /W4 /WX)

if(DEFINED RUNTIME_ARTIFACT_ROOT)
    add_executable(HelenRealRuntimeBootstrapHost RealRuntimeHost.cpp)
    target_compile_features(HelenRealRuntimeBootstrapHost PRIVATE cxx_std_20)
    target_compile_options(HelenRealRuntimeBootstrapHost PRIVATE /W4 /WX)
    target_link_libraries(HelenRealRuntimeBootstrapHost PRIVATE
        "${RUNTIME_ARTIFACT_ROOT}/HelenGameHook.lib" "${RUNTIME_ARTIFACT_ROOT}/dinput8.lib")
    add_custom_command(TARGET HelenRealRuntimeBootstrapHost POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RUNTIME_ARTIFACT_ROOT}/HelenGameHook.dll" "$<TARGET_FILE_DIR:HelenRealRuntimeBootstrapHost>/HelenGameHook.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RUNTIME_ARTIFACT_ROOT}/dinput8.dll" "$<TARGET_FILE_DIR:HelenRealRuntimeBootstrapHost>/dinput8.dll")
endif()
