cmake_minimum_required(VERSION 3.22)
project(RacerNoLonger VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(RacerNoLonger
    COMPANY_NAME "Racer"
    PLUGIN_MANUFACTURER_CODE Racr
    PLUGIN_CODE Rnlg
    FORMATS VST3
    PRODUCT_NAME "Racer no longer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE)

juce_generate_juce_header(RacerNoLonger)

target_sources(RacerNoLonger PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(RacerNoLonger PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RacerNoLonger PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
