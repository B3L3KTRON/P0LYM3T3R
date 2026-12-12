cmake_minimum_required (VERSION 3.22)
project (P0LYM3T3R VERSION 0.1.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS-Mindestversion")
if (APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal Binary")
endif()

option (P0LY_BUILD_PLUGIN "JUCE-Plugin und Standalone bauen" ON)
option (P0LY_BUILD_TESTS  "Engine-Tests bauen" ON)

# ---------- Engine-Tests (ohne JUCE) ----------
if (P0LY_BUILD_TESTS)
    enable_testing()
    add_executable (p0ly_tests tests/EuclidTests.cpp)
    add_test (NAME euclid COMMAND p0ly_tests)
endif()

if (NOT P0LY_BUILD_PLUGIN)
    return()
endif()

# ---------- JUCE ----------
# Lokale Kopie über -DJUCE_PATH=/pfad/zu/JUCE, sonst automatischer Download
set (JUCE_PATH "" CACHE PATH "Pfad zu einer lokalen JUCE-Kopie")
if (JUCE_PATH)
    add_subdirectory (${JUCE_PATH} JUCE)
else()
    include (FetchContent)
    FetchContent_Declare (JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (JUCE)
endif()

set (P0LY_FORMATS VST3 Standalone)
if (APPLE)
    list (APPEND P0LY_FORMATS AU)
endif()

juce_add_plugin (P0LYM3T3R
    PRODUCT_NAME              "P0LYM3T3R"
    COMPANY_NAME              "B3L3KTRON"
    BUNDLE_ID                 "de.b3l3ktron.p0lym3t3r"
    PLUGIN_MANUFACTURER_CODE  B3lk
    PLUGIN_CODE               P0ly
    FORMATS                   ${P0LY_FORMATS}
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         TRUE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    ICON_BIG                  "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png"
    AU_MAIN_TYPE              kAudioUnitType_MusicDevice
    VST3_CATEGORIES           Instrument Generator
    MICROPHONE_PERMISSION_ENABLED FALSE)

target_sources (P0LYM3T3R PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions (P0LYM3T3R PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_MP3AUDIOFORMAT=0)

target_link_libraries (P0LYM3T3R
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_audio_devices
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------- Headless-Render-Test gegen den echten Prozessor ----------
if (P0LY_BUILD_TESTS)
    juce_add_console_app (p0ly_render_test PRODUCT_NAME "p0ly_render_test")
    target_sources (p0ly_render_test PRIVATE tests/RenderTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions (p0ly_render_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=0
        JucePlugin_Name="P0LYM3T3R" JucePlugin_Build_Standalone=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries (p0ly_render_test PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_audio_devices
        PUBLIC juce::juce_recommended_config_flags)
    add_test (NAME render COMMAND p0ly_render_test)
endif()
