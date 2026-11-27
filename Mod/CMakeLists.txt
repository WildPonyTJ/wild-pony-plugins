# Wild Pony - Mod: vibrato + stereo chorus
juce_add_plugin(WildPonyMod
    COMPANY_NAME "Wild Pony"
    COMPANY_WEBSITE ""
    BUNDLE_ID "com.wildpony.mod"
    PLUGIN_MANUFACTURER_CODE Wpny
    PLUGIN_CODE Wpmd
    AAX_CATEGORY AAX_ePlugInCategory_Modulation
    FORMATS ${WP_FORMATS}
    PRODUCT_NAME "Wild Pony - Mod"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Modulation)

target_include_directories(WildPonyMod PRIVATE ${CMAKE_SOURCE_DIR}/Shared)

target_sources(WildPonyMod PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(WildPonyMod PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(WildPonyMod
    PRIVATE
        WildPonyAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
