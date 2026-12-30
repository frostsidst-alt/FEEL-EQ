cmake_minimum_required(VERSION 3.22)
project(FEEL VERSION 0.1.0 LANGUAGES C CXX)
if(NOT APPLE)
  message(FATAL_ERROR "The FEEL Audio Unit must be built on macOS. The DSP tests can run on any platform.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(FEEL
    COMPANY_NAME "FEEL Audio"
    BUNDLE_ID "com.feel-audio.feel-eq"
    PLUGIN_MANUFACTURER_CODE Flee
    PLUGIN_CODE FeE1
    FORMATS AU
    PRODUCT_NAME "FEEL"
    DESCRIPTION "Six-band musical equalizer"
    AU_MAIN_TYPE kAudioUnitType_Effect
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(FEEL PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(FEEL PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(FEEL PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
add_executable(feel_dsp_test tests/dsp_test.cpp)
enable_testing()
add_test(NAME FEEL_DSP COMMAND feel_dsp_test)
# Assertions must remain active in release tests.
target_compile_options(feel_dsp_test PRIVATE -UNDEBUG)
