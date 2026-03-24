# CMakeLists.txt - FastDAW Tests (Sprint 1)
# TINTIN - Infrastructure QA

cmake_minimum_required(VERSION 3.15)

# Catch2 - Header-only mode
# Download from: https://github.com/catchorg/Catch2/releases
# Place catch.hpp in this directory

# Test sources
set(TEST_SOURCES
    TestRunner.cpp
    TestSimpleOscillator.cpp
    TestTrack.cpp
    TestExporter.cpp
    TestIntegration.cpp
    test_loop_cells.cpp
)

# AudioEngine sources to test
set(AUDIOENGINE_SOURCES
    ../AudioEngine/SimpleOscillator.cpp
    ../AudioEngine/Track.cpp
    ../AudioEngine/Exporter.cpp
    ../AudioEngine/AudioEngineCore.cpp
    ../AudioEngine/LoopCellManager.cpp
)

# Test executable
add_executable(fastdaw_tests ${TEST_SOURCES} ${AUDIOENGINE_SOURCES})

# Include directories
target_include_directories(fastdaw_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# C++17 standard
set_target_properties(fastdaw_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Compiler warnings
if(MSVC)
    target_compile_options(fastdaw_tests PRIVATE /W4)
else()
    target_compile_options(fastdaw_tests PRIVATE -Wall -Wextra -pedantic)
endif()

# Enable testing
enable_testing()
add_test(NAME AllTests COMMAND fastdaw_tests)
