cmake_minimum_required(VERSION 3.14)
project(OpenKeyEngineTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Sources/OpenKey/engine")

add_executable(openkey_engine_tests
    test_engine.cpp
    "${ENGINE_DIR}/Engine.cpp"
    "${ENGINE_DIR}/Vietnamese.cpp"
    "${ENGINE_DIR}/Macro.cpp"
    "${ENGINE_DIR}/SmartSwitchKey.cpp"
    "${ENGINE_DIR}/ConvertTool.cpp"
)

target_include_directories(openkey_engine_tests PRIVATE "${ENGINE_DIR}")

if(UNIX AND NOT APPLE)
    target_compile_definitions(openkey_engine_tests PRIVATE LINUX)
endif()

if(WIN32)
    target_compile_definitions(openkey_engine_tests PRIVATE NOMINMAX _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
endif()

if(MSVC)
    target_compile_options(openkey_engine_tests PRIVATE /utf-8)
else()
    target_compile_options(openkey_engine_tests PRIVATE -Wno-deprecated-declarations)
endif()

enable_testing()
add_test(NAME openkey_engine_tests COMMAND openkey_engine_tests)
