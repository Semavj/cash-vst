cmake_minimum_required(VERSION 3.22)

# Prefer g++-13 on Linux when the default clang toolchain cannot link libstdc++.
if(UNIX AND NOT APPLE AND NOT CMAKE_CXX_COMPILER)
    find_program(CASH_GXX NAMES g++-13 g++)
    find_program(CASH_GCC NAMES gcc-13 gcc)
    if(CASH_GXX AND CASH_GCC)
        set(CMAKE_CXX_COMPILER "${CASH_GXX}" CACHE FILEPATH "C++ compiler" FORCE)
        set(CMAKE_C_COMPILER "${CASH_GCC}" CACHE FILEPATH "C compiler" FORCE)
    endif()
endif()

# These must be set before project() so the macOS compiler and linker pick them up.
if(APPLE)
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    endif()
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
    endif()
endif()

project(CashVST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(CASH_BUILD_PLUGINS "Build Cash plugin targets" ON)
option(CASH_BUILD_TESTS "Build Cash DSP verification tests" ON)
option(CASH_COPY_PLUGIN_AFTER_BUILD "Copy plugins to the system plugin folders after build" OFF)

set(CASH_JUCE_TAG "8.0.18-security" CACHE STRING "Pinned JUCE 8 git tag")
set(CASH_AAX_SDK_PATH "" CACHE PATH "Path to the Avid AAX SDK. When set, AAX targets are enabled.")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ${CASH_JUCE_TAG}
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

if(CASH_AAX_SDK_PATH)
    if(NOT EXISTS "${CASH_AAX_SDK_PATH}")
        message(FATAL_ERROR "CASH_AAX_SDK_PATH does not exist: ${CASH_AAX_SDK_PATH}")
    endif()
    juce_set_aax_sdk_path("${CASH_AAX_SDK_PATH}")
    message(STATUS "Cash VST: AAX enabled with SDK at ${CASH_AAX_SDK_PATH}")
else()
    message(STATUS "Cash VST: AAX disabled (pass -DCASH_AAX_SDK_PATH=/path/to/AAX_SDK to enable)")
endif()

set(CASH_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CASH_PLUGIN_FORMATS AU)
endif()
if(CASH_AAX_SDK_PATH)
    list(APPEND CASH_PLUGIN_FORMATS AAX)
endif()

juce_add_binary_data(CashAssets
    HEADER_NAME CashAssets.h
    NAMESPACE CashAssets
    SOURCES
        assets/cash-rack-logo.jpg
)

add_subdirectory(libs/cash_dsp)
add_subdirectory(libs/cash_ui)

include(cmake/CashPlugin.cmake)

if(CASH_BUILD_PLUGINS)
    add_subdirectory(plugins/CashRack)
    add_subdirectory(plugins/standalone)
endif()

if(CASH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

option(CASH_BUILD_SNAPSHOTS "Build the headless UI screenshot tool" ON)
if(CASH_BUILD_SNAPSHOTS)
    add_subdirectory(tools)
endif()
