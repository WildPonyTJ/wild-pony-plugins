#pragma once
#include <juce_core/juce_core.h>
#include <vector>

// Factory presets, one list per side. Values are in the plugin's real units.
struct SidePreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

inline const std::vector<SidePreset>& wobblePresets()
{
    static const std::vector<SidePreset> p {
        { "Classic Warble",  { {"vb_rate", 5.5f}, {"vb_depth", 0.45f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Subtle Drift",    { {"vb_rate", 2.2f}, {"vb_depth", 0.18f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Tape Sag",        { {"vb_rate", 0.9f}, {"vb_depth", 0.35f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Seasick",         { {"vb_rate", 1.6f}, {"vb_depth", 0.85f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Fast Shiver",     { {"vb_rate", 9.0f}, {"vb_depth", 0.25f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Slow Bloom",      { {"vb_rate", 4.0f}, {"vb_depth", 0.45f}, {"vb_rise", 2.2f}, {"vb_latch", 1} } },
        { "Doppler Swirl",   { {"vb_rate", 7.0f}, {"vb_depth", 0.70f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Detuned Ghost",   { {"vb_rate", 3.2f}, {"vb_depth", 0.12f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Broken Cassette", { {"vb_rate", 0.5f}, {"vb_depth", 0.60f}, {"vb_rise", 0.0f}, {"vb_latch", 1} } },
        { "Hold to Bend",    { {"vb_rate", 5.0f}, {"vb_depth", 0.60f}, {"vb_rise", 1.2f}, {"vb_latch", 0} } },
    };
    return p;
}

inline const std::vector<SidePreset>& shimmerPresets()
{
    static const std::vector<SidePreset> p {
        { "Classic Stereo",   { {"ch_mode", 0}, {"ch_speed", 0.80f}, {"ch_width", 0.60f}, {"ch_delay", 0.40f}, {"ch_int", 0.30f} } },
        { "Shimmer Wide",     { {"ch_mode", 0}, {"ch_speed", 0.45f}, {"ch_width", 0.85f}, {"ch_delay", 0.55f}, {"ch_int", 0.20f} } },
        { "Slow Ocean",       { {"ch_mode", 0}, {"ch_speed", 0.15f}, {"ch_width", 0.90f}, {"ch_delay", 0.70f}, {"ch_int", 0.15f} } },
        { "Thick Doubler",    { {"ch_mode", 0}, {"ch_speed", 1.60f}, {"ch_width", 0.35f}, {"ch_delay", 0.75f}, {"ch_int", 0.10f} } },
        { "Glassy 80s",       { {"ch_mode", 0}, {"ch_speed", 1.10f}, {"ch_width", 0.50f}, {"ch_delay", 0.25f}, {"ch_int", 0.35f} } },
        { "Jet Flange",       { {"ch_mode", 1}, {"ch_speed", 0.12f}, {"ch_width", 0.90f}, {"ch_delay", 0.30f}, {"ch_int", 0.75f} } },
        { "Metallic Sweep",   { {"ch_mode", 1}, {"ch_speed", 0.50f}, {"ch_width", 0.70f}, {"ch_delay", 0.10f}, {"ch_int", 0.85f} } },
        { "Subtle Flange",    { {"ch_mode", 1}, {"ch_speed", 0.25f}, {"ch_width", 0.50f}, {"ch_delay", 0.50f}, {"ch_int", 0.35f} } },
        { "Stereo Wobble",    { {"ch_mode", 2}, {"ch_speed", 1.20f}, {"ch_width", 0.45f}, {"ch_delay", 0.35f}, {"ch_int", 0.00f} } },
        { "Spinning Speaker", { {"ch_mode", 2}, {"ch_speed", 5.50f}, {"ch_width", 0.30f}, {"ch_delay", 0.30f}, {"ch_int", 0.10f} } },
    };
    return p;
}
