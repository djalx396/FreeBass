cmake_minimum_required(VERSION 3.22)

# macOS 10.15 Catalina and later (Intel). The Apple Silicon half always needs 11.0.
# Must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS")

project(FreeBass VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: use ./JUCE if present, otherwise fetch it.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# 396 Core 0.8.2 (a copy of its module lives in modules/core396)
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/modules/core396")

set(FB_FORMATS VST3)
if(APPLE)
    list(APPEND FB_FORMATS AU)
endif()

juce_add_plugin(FreeBass
    COMPANY_NAME "Chris"
    BUNDLE_ID "com.chris.freebass"
    PLUGIN_MANUFACTURER_CODE Chrs
    PLUGIN_CODE FBas
    FORMATS ${FB_FORMATS}
    PRODUCT_NAME "FreeBass"
    DESCRIPTION "Psychoacoustic bass enhancer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Fx EQ
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(FreeBass PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(FreeBass PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(FreeBass
    PRIVATE core396 juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# factory presets (.396preset files in Presets/), built into the plug-in
include(cmake/Presets.cmake)
freebass_add_presets(FreeBass "${CMAKE_CURRENT_SOURCE_DIR}/Presets")

# Offline engine test (no JUCE): run_engine in.wav out.wav freq int gain orig
add_executable(run_engine tests/run_engine.cpp)

# Local tests (not built on GitHub): cmake -DFREEBASS_BUILD_TESTS=ON
option(FREEBASS_BUILD_TESTS "Build the local FreeBass tests" OFF)
if(FREEBASS_BUILD_TESTS)
    juce_add_console_app(FreeBassTests PRODUCT_NAME "FreeBassTests")
    target_sources(FreeBassTests PRIVATE tests/plugin_tests.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(FreeBassTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="FreeBass"
        JucePlugin_VersionString="0.3.0" JucePlugin_Build_Standalone=0 JUCE_MODAL_LOOPS_PERMITTED=1 FREEBASS_NO_PLUGIN_ENTRY=1)
    target_link_libraries(FreeBassTests PRIVATE core396 juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp
        juce::juce_recommended_config_flags)
    freebass_add_presets(FreeBassTests "${CMAKE_CURRENT_SOURCE_DIR}/Presets")
endif()
