#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "WildPonyDSP.h"
#include "Presets.h"

class WildPonyProcessor : public juce::AudioProcessor
{
public:
    WildPonyProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Wild Pony - Mod"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets. side 0 = Wobble, side 1 = Shimmer Ride
    static const juce::StringArray& sideKeys (int side);
    void applyValues (const std::vector<std::pair<juce::String, float>>& values);
    void applyFactory (int side, int index);
    juce::File userPresetFolder (int side) const;
    juce::Array<juce::File> userPresets (int side) const;
    bool saveUserPreset (int side, const juce::String& name);
    bool loadUserPreset (int side, const juce::File& file);
    juce::String getPresetName (int side) const;
    void setPresetName (int side, const juce::String& name);

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    WildPonyDSP dsp;
    juce::AudioBuffer<float> scratch;
    WildPonyParams readParams() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WildPonyProcessor)
};
