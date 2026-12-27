# Faflov Delay — VST3 plugin (JUCE 8, CMake)
# Faflov tempo-sync / ping-pong delay. Embedded fonts use the SIL OFL;
# third-party framework and SDK terms are listed in THIRD_PARTY_NOTICES.md.
#
# Windows (primary target):
#   cmake -B build -A x64
#   cmake --build build --config Release
#   -> build/FaflovDelay_artefacts/Release/VST3/Faflov Delay.vst3
#
# Cross-compile Windows x64 from Linux:
#   cmake -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-zig-mingw-w64-x86_64.cmake \
#       -DJUCE_DIR=/absolute/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-win --config Release
#
# Linux / macOS native:
#   cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=/absolute/path/to/JUCE
#   cmake --build build --config Release
cmake_minimum_required(VERSION 3.22)

project(FaflovDelay VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (MSVC)
    add_compile_options(/W3 /utf-8)
endif()

# Target hardware: Zeon's Intel Core Ultra 5 125H (AVX2/FMA).
# Release builds target x86-64-v3 where supported (Rotary pattern).
if (CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    if (MSVC)
        add_compile_options(/arch:AVX2)
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        if (CMAKE_CXX_COMPILER MATCHES "zig")
            add_compile_options(-mcpu=x86_64_v3)
        else()
            add_compile_options(-march=x86-64-v3)
        endif()
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_compile_options(-march=x86-64-v3)
    endif()
endif()

# Linux verification-build workaround (Rotary pattern): the VM lost
# its X11 -dev headers (Xrandr / Xinerama / XCursor) and apt is
# unavailable, so disable those optional JUCE features on Linux.
# They only affect multi-monitor info and custom cursors in the
# standalone/editor on Linux; the Windows VST3 is unaffected.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_definitions(JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()

# ---------------------------------------------------------------- JUCE
# Resolve JUCE_DIR to an absolute path (Rotary pattern): a relative
# path breaks when make auto-runs cmake from the build directory.
include(FetchContent)
set(_juce_dir_ok FALSE)
if (DEFINED JUCE_DIR)
    get_filename_component(_juce_dir_abs "${JUCE_DIR}" ABSOLUTE
                           BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if (EXISTS "${_juce_dir_abs}/CMakeLists.txt")
        set(_juce_dir_ok TRUE)
    endif()
endif()
if (_juce_dir_ok)
    message(STATUS "Using local JUCE at ${_juce_dir_abs}")
    add_subdirectory(${_juce_dir_abs} ${CMAKE_BINARY_DIR}/juce)
else()
    message(STATUS "Fetching JUCE 8.0.14 from GitHub (first configure only)")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.14
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Cross-compiling (zig + MinGW): Standalone needs DirectX import
# libs the zig sysroot does not ship, so cross builds only produce
# the VST3. Native builds keep Standalone for testing.
if (CMAKE_CROSSCOMPILING)
    set(_delay_formats VST3)
else()
    set(_delay_formats VST3 Standalone)
endif()

juce_add_plugin(FaflovDelay
    COMPANY_NAME "Faflov"
    COMPANY_WEBSITE "https://github.com/ZeonTW"
    PLUGIN_MANUFACTURER_CODE FaFl
    PLUGIN_CODE OvDl
    BUNDLE_ID com.faflov.delay
    PRODUCT_NAME "Faflov Delay"
    PLUGIN_NAME "Faflov Delay"
    FORMATS ${_delay_formats}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx;Delay"
    VST3_AUTO_MANIFEST FALSE
    DESCRIPTION "Tempo-sync ping-pong delay with filtered feedback, ducking and warm repeats"
)

# Embedded brand/UI fonts (Caveat + Inter, SIL OFL 1.1) + logo mark.
juce_add_binary_data(FaflovDelayFonts
    SOURCES
        Assets/Fonts/Caveat-Bold.ttf
        Assets/Fonts/Inter-Regular.ttf
        Assets/Fonts/Inter-Bold.ttf
        ../shared/FaflovLogoMark.png
)

target_sources(FaflovDelay PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/OverflowFonts.cpp
)

target_compile_definitions(FaflovDelay PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_DIRECTWRITE=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_ASIO=0  # explicit opt-out: JUCE >= 8.0.11 bundles GPLv3 ASIO sources; standalone must not enable ASIO
)

target_link_libraries(FaflovDelay PRIVATE
    FaflovDelayFonts
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
)

# Shared Faflov helpers (repo-root shared/).
target_include_directories(FaflovDelay PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../shared
)

set_target_properties(FaflovDelay PROPERTIES
    OUTPUT_NAME "Faflov Delay"
)

# ---------------------------------------------------------------- Tests
# Offline DSP/GUI test harness (native builds only).
#   ./build/DelayTests [--gui-smoke | --screenshots <dir>]
if (NOT CMAKE_CROSSCOMPILING)
    add_executable(DelayTests
        tests/TestMain.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/OverflowFonts.cpp
    )
    target_include_directories(DelayTests PRIVATE
        Source
        ${CMAKE_CURRENT_SOURCE_DIR}/../shared
    )
    target_compile_definitions(DelayTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_ASIO=0  # explicit opt-out: JUCE >= 8.0.11 bundles GPLv3 ASIO sources; standalone must not enable ASIO
        JUCE_STANDALONE_APPLICATION=0
    )
    target_link_libraries(DelayTests PRIVATE
        FaflovDelayFonts
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
    )
endif()
