cmake_minimum_required(VERSION 3.22)
project(HUNTERICE_GBDV_2 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HUNTERICE_GBDV_2
    COMPANY_NAME "Hunterice Records"
    BUNDLE_ID "com.huntericerecords.gbdv2"
    PLUGIN_MANUFACTURER_CODE Hntr
    PLUGIN_CODE HGB2
    FORMATS VST3
    PRODUCT_NAME "Hunterice Records - GBDV 2"
    DESCRIPTION "Universal audio multi-processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# Generate JuceHeader.h for the plugin target before compiling project sources.
juce_generate_juce_header(HUNTERICE_GBDV_2)

target_sources(HUNTERICE_GBDV_2 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/CompactPedalScreen.cpp
    Source/CompactPedalScreen.h
    Source/EffectChainModel.h
    Source/DriveChainDSP.h
)

target_compile_definitions(HUNTERICE_GBDV_2 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(HUNTERICE_GBDV_2 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# Lightweight deterministic DSP math tests (no audio device or DAW required).
enable_testing()
add_executable(GBDV2_DSP_Tests tests/DSPMathTests.cpp)
target_include_directories(GBDV2_DSP_Tests PRIVATE Source)
add_test(NAME GBDV2_DSP_Tests COMMAND GBDV2_DSP_Tests)
