cmake_minimum_required(VERSION 3.20)
project(goreCoreTests LANGUAGES CXX)

# Standalone entry point for CPU tests. The engine build uses vcpkg instead.
find_package(Catch2 3 CONFIG QUIET)
if (NOT Catch2_FOUND)
    include(FetchContent)
    if (POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif ()
    FetchContent_Declare(Catch2
        URL https://codeload.github.com/catchorg/Catch2/tar.gz/refs/tags/v3.7.1
        URL_HASH SHA256=c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif ()

add_executable(goreCoreTests
    BitReaderWriterTest.cpp
    ../Utilities/BitReader.cpp
    ../Utilities/BitWriter.cpp
    ../Memory/OffsetAllocator.cpp
    ../Memory/OffsetAllocatorTest.cpp
    ../Rendering/PoolHandleTest.cpp
)
target_compile_features(goreCoreTests PRIVATE cxx_std_20)
target_compile_definitions(goreCoreTests PRIVATE ENABLE_TEST)
target_include_directories(goreCoreTests PRIVATE ..)
target_link_libraries(goreCoreTests PRIVATE Catch2::Catch2WithMain)

enable_testing()
include(Catch)
catch_discover_tests(goreCoreTests)
