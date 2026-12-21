# TAPECRAFT — Multi-Engine Tape Processor
# Universal, platform-independent JUCE 8 / CMake project.
#
# NOTE: Nothing in this repository downloads anything. JUCE must be provided locally
#       (git submodule or any local checkout) via TAPECRAFT_JUCE_DIR.
#
#   cmake -B build -DTAPECRAFT_JUCE_DIR=/path/to/JUCE
#   cmake --build build --config Release
#
cmake_minimum_required (VERSION 3.22)

if (APPLE)
    set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    # Universal binary: -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
endif()

project (TAPECRAFT VERSION 0.9.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

option (TAPECRAFT_BUILD_TESTS "Build the TapecraftTests console application" ON)
option (TAPECRAFT_MINIMAL_LINUX_DEPS "Linux: build without ALSA/JACK and optional X11 extensions (headless/CI machines)" OFF)
option (TAPECRAFT_BUILD_TOOLS "Build TapecraftDemo (offline demo-audio renderer + GUI screenshots)" OFF)
option (TAPECRAFT_BUILD_AAX   "Add the AAX format (requires the AAX SDK and an Avid developer agreement)" OFF)
set (TAPECRAFT_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External/JUCE" CACHE PATH "Path to a local JUCE 8.x checkout")
set (TAPECRAFT_AAX_SDK_DIR "" CACHE PATH "Path to the AAX SDK (only with TAPECRAFT_BUILD_AAX)")

if (NOT EXISTS "${TAPECRAFT_JUCE_DIR}/CMakeLists.txt")
    message (FATAL_ERROR
        "JUCE not found at '${TAPECRAFT_JUCE_DIR}'.\n"
        "Provide a local JUCE 8 checkout, e.g.  -DTAPECRAFT_JUCE_DIR=/path/to/JUCE  (see Documentation/BUILD.md)")
endif()

add_subdirectory ("${TAPECRAFT_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

# ---------------------------------------------------------------------------------------------
set (TAPECRAFT_FORMATS VST3 Standalone)
if (APPLE)
    list (APPEND TAPECRAFT_FORMATS AU)
endif()
if (TAPECRAFT_BUILD_AAX)
    if (NOT EXISTS "${TAPECRAFT_AAX_SDK_DIR}")
        message (FATAL_ERROR "TAPECRAFT_BUILD_AAX=ON but TAPECRAFT_AAX_SDK_DIR is not set to a valid AAX SDK.")
    endif()
    juce_set_aax_sdk_path ("${TAPECRAFT_AAX_SDK_DIR}")
    list (APPEND TAPECRAFT_FORMATS AAX)
endif()

juce_add_plugin (Tapecraft
    COMPANY_NAME                "Magneto Audio"
    COMPANY_WEBSITE             "https://example.invalid"
    BUNDLE_ID                   "com.magnetoaudio.tapecraft"
    PLUGIN_MANUFACTURER_CODE    Mgnt
    PLUGIN_CODE                 Tpcf
    FORMATS                     ${TAPECRAFT_FORMATS}
    PRODUCT_NAME                "TAPECRAFT"
    DESCRIPTION                 "Multi-Engine Analog Tape Processor"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Distortion Reverb
    AU_MAIN_TYPE                kAudioUnitType_MusicEffect
    AAX_CATEGORY                AAX_ePlugInCategory_Harmonic
    HARDENED_RUNTIME_ENABLED    TRUE)

file (GLOB_RECURSE TAPECRAFT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")

target_sources (Tapecraft PRIVATE ${TAPECRAFT_SOURCES})
target_include_directories (Tapecraft PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

set (TAPECRAFT_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

if (TAPECRAFT_MINIMAL_LINUX_DEPS)
    list (APPEND TAPECRAFT_DEFINITIONS JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0
                                       JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=1 JUCE_USE_XRENDER=1)
endif()

target_compile_definitions (Tapecraft PUBLIC ${TAPECRAFT_DEFINITIONS})

target_link_libraries (Tapecraft
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------------------------
if (TAPECRAFT_BUILD_TESTS)
    juce_add_console_app (TapecraftTests PRODUCT_NAME "TapecraftTests")
    file (GLOB TAPECRAFT_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp")
    target_sources (TapecraftTests PRIVATE ${TAPECRAFT_TEST_SOURCES} ${TAPECRAFT_SOURCES})
    target_include_directories (TapecraftTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions (TapecraftTests PRIVATE ${TAPECRAFT_DEFINITIONS} TAPECRAFT_TESTS=1 JUCE_UNIT_TESTS=1)
    target_link_libraries (TapecraftTests
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

# ---------------------------------------------------------------------------------------------
if (TAPECRAFT_BUILD_TOOLS)
    juce_add_console_app (TapecraftDemo PRODUCT_NAME "TapecraftDemo")
    target_sources (TapecraftDemo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Tools/DemoRenderer.cpp" ${TAPECRAFT_SOURCES})
    target_include_directories (TapecraftDemo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    set (TAPECRAFT_DEMO_DEFINITIONS ${TAPECRAFT_DEFINITIONS})
    list (REMOVE_ITEM TAPECRAFT_DEMO_DEFINITIONS JUCE_MODAL_LOOPS_PERMITTED=0)
    target_compile_definitions (TapecraftDemo PRIVATE ${TAPECRAFT_DEMO_DEFINITIONS} JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries (TapecraftDemo PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
