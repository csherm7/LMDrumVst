cmake_minimum_required(VERSION 3.22)
project(LMDrumController VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build Universal Binary (arm64 + x86_64) for Ableton compatibility
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")

# ---- JUCE ----
# Option A: If JUCE is installed via CPM / FetchContent
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
)
FetchContent_MakeAvailable(JUCE)

# ---- Plugin Target ----
juce_add_plugin(LMDrumController
    COMPANY_NAME           "CeeshAudio"
    IS_SYNTH               TRUE
    NEEDS_MIDI_INPUT       TRUE
    NEEDS_MIDI_OUTPUT      TRUE
    IS_MIDI_EFFECT         FALSE
    PLUGIN_MANUFACTURER_CODE Cesh
    PLUGIN_CODE            LmDr
    FORMATS                VST3 Standalone
    PRODUCT_NAME           "LM Drum Controller"
    DESCRIPTION            "MIDI controller for Behringer LM Drum & RD-9"
)

target_sources(LMDrumController
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/StepSequencer.cpp
        Source/DrumPadComponent.cpp
        Source/CCKnobComponent.cpp
)

target_compile_definitions(LMDrumController
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(LMDrumController
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_devices
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
