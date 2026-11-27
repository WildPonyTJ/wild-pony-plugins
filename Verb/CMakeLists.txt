# Wild Pony - Verb: hall reverb + shimmer + freeze
juce_add_plugin(WildPonyVerb
    COMPANY_NAME "Wild Pony"
    COMPANY_WEBSITE ""
    BUNDLE_ID "com.wildpony.verb"
    PLUGIN_MANUFACTURER_CODE Wpny
    PLUGIN_CODE Wpvb
    AAX_CATEGORY AAX_ePlugInCategory_Reverb
    FORMATS ${WP_FORMATS}
    PRODUCT_NAME "Wild Pony - Verb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Reverb)

target_include_directories(WildPonyVerb PRIVATE ${CMAKE_SOURCE_DIR}/Shared)

target_sources(WildPonyVerb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(WildPonyVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(WildPonyVerb
    PRIVATE
        WildPonyAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
