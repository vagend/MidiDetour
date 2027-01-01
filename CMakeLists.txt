cmake_minimum_required(VERSION 3.22)
project(MidiDetour VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded on the first build (needs internet once). Pinned to a known release.
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# VST3 has no MIDI-effect type, so this is an "instrument" with MIDI in and MIDI out
# and a silent audio output. AU is left out: Reaper doesn't pass MIDI out of AU plugins.
juce_add_plugin(MidiDetour
    COMPANY_NAME "Midi Detour"
    PRODUCT_NAME "Midi Detour"
    PLUGIN_MANUFACTURER_CODE Mdtr
    PLUGIN_CODE Mdt1
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Tools
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(MidiDetour PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# The built-in kit maps, made by test/make-cases.sh from the app.
juce_add_binary_data(MidiDetourMaps HEADER_NAME BuiltInMaps.h NAMESPACE BuiltInMaps
    SOURCES kits/presets.project.json)

target_compile_definitions(MidiDetour PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MidiDetour
    PRIVATE
        MidiDetourMaps
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
