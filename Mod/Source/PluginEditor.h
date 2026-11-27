#pragma once
#include "PluginProcessor.h"
#include "WildPonyLook.h"

// One side of the faceplate: title, jewel, preset row, knobs, switches.
class SidePanel : public juce::Component
{
public:
    SidePanel (WildPonyProcessor& p, int side);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                       // called by the editor's timer

private:
    void rebuildPresetMenu();
    void markEdited();

    WildPonyProcessor& proc;
    const int side;
    const juce::Colour accent, glow;
    juce::String title, subtitle;

    wp::Jewel jewel;
    juce::ComboBox presetBox;
    juce::TextEditor nameBox;
    juce::TextButton saveButton { "Save" };
    juce::OwnedArray<wp::Knob> knobs;
    wp::Stomp stomp;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stompAttachment;
    juce::OwnedArray<juce::TextButton> modeButtons;   // Latch/Unlatch or Chorus/Flanger/Pitch mod
    juce::TextButton holdButton { "Hold to wobble" };
    juce::Array<juce::File> userFiles;
    juce::String lastPresetName;
};

class WildPonyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WildPonyEditor (WildPonyProcessor&);
    ~WildPonyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    wp::Look look;
    juce::Image wordmark;
    SidePanel wobble, shimmer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WildPonyEditor)
};
