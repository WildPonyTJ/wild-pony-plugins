#pragma once
#include "PluginProcessor.h"
#include "WildPonyLook.h"

class VerbEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VerbEditor (VerbProcessor&);
    ~VerbEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPresetMenu();
    void markEdited();

    VerbProcessor& proc;
    wp::Look look;
    juce::Image wordmark;

    std::unique_ptr<wp::Knob> mixKnob;
    juce::OwnedArray<wp::Knob> knobs;
    juce::ComboBox presetBox;
    juce::TextEditor nameBox;
    juce::TextButton saveButton { "Save" };
    juce::OwnedArray<juce::TextButton> charButtons;
    wp::Stomp freezeSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;
    wp::Jewel freezeJewel { wp::glowTeal };
    juce::Array<juce::File> userFiles;
    juce::String lastPresetName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerbEditor)
};
