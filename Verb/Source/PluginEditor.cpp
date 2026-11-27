#include "PluginEditor.h"

VerbEditor::VerbEditor (VerbProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    wordmark = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize);
    auto& st = proc.apvts;

    // the hero knob
    mixKnob = std::make_unique<wp::Knob> (st, "mix", "Mix", wp::rust);
    mixKnob->labelSize = 18.0f;
    mixKnob->slider.setMouseDragSensitivity (320);
    mixKnob->slider.onDragStart = [this] { markEdited(); };
    addAndMakeVisible (*mixKnob);

    const char* ids[]    = { "pre", "size", "decay", "damp", "lowcut", "mod", "shimmer", "width" };
    const char* labels[] = { "Pre-delay", "Size", "Decay", "Darkness", "Low cut", "Motion", "Shimmer", "Width" };
    for (int i = 0; i < 8; ++i)
    {
        auto* k = knobs.add (new wp::Knob (st, ids[i], labels[i], wp::teal));
        k->slider.onDragStart = [this] { markEdited(); };
        addAndMakeVisible (k);
    }

    presetBox.setTitle ("Preset");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id <= 100) proc.applyFactory (id - 1);
        else if (id > 100 && juce::isPositiveAndBelow (id - 101, userFiles.size())) proc.loadUserPreset (userFiles[id - 101]);
    };
    addAndMakeVisible (presetBox);
    nameBox.setTextToShowWhenEmpty ("Name your sound", wp::soft);
    nameBox.setFont (wp::font (15.0f));
    nameBox.setIndents (8, 9);
    nameBox.setTitle ("Preset name");
    nameBox.onReturnKey = [this] { saveButton.triggerClick(); };
    addAndMakeVisible (nameBox);
    saveButton.onClick = [this]
    {
        auto name = nameBox.getText().trim();
        if (name.isEmpty()) { nameBox.grabKeyboardFocus(); return; }
        if (proc.saveUserPreset (name)) { nameBox.clear(); rebuildPresetMenu(); }
    };
    addAndMakeVisible (saveButton);
    rebuildPresetMenu();

    freezeSwitch.setTitle ("Freeze");
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "freeze", freezeSwitch);
    addAndMakeVisible (freezeSwitch);
    addAndMakeVisible (freezeJewel);

    setSize (1000, 580);
    startTimerHz (20);
}

VerbEditor::~VerbEditor() { setLookAndFeel (nullptr); }

void VerbEditor::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    const auto& factory = verbPresets();
    for (int i = 0; i < (int) factory.size(); ++i) presetBox.addItem (factory[(size_t) i].name, i + 1);
    userFiles = proc.userPresets();
    if (! userFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("Yours");
        for (int i = 0; i < userFiles.size(); ++i) presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), 101 + i);
    }
    lastPresetName = "\x01";
}

void VerbEditor::markEdited() { proc.setPresetName ({}); }

void VerbEditor::timerCallback()
{
    const auto name = proc.getPresetName();
    if (name != lastPresetName)
    {
        lastPresetName = name;
        presetBox.setText (name.isEmpty() ? "(edited)" : name, juce::dontSendNotification);
    }
    freezeJewel.setLit (proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f);
}

void VerbEditor::paint (juce::Graphics& g)
{
    wp::faceplate (g, getLocalBounds());
    const float h = 52.0f, w = h * (float) wordmark.getWidth() / (float) wordmark.getHeight();
    g.setOpacity (1.0f);
    g.drawImage (wordmark, { 40.0f, 40.0f, w, h }, juce::RectanglePlacement::stretchToFit);
    g.setColour (wp::soft);
    g.setFont (wp::font (13.0f, false, 0.32f));
    g.drawText ("VERB  /  HALL + SHIMMER + FREEZE", getWidth() - 440, 66, 400, 20, juce::Justification::centredRight);
    wp::groove (g, 40.0f, 122.0f, (float) getWidth() - 40.0f, 122.0f);
    wp::groove (g, 380.0f, 152.0f, 380.0f, (float) getHeight() - 40.0f);

    g.setColour (wp::soft);
    g.setFont (wp::font (13.0f, false, 0.2f));
    g.drawText ("PRESET", 420, 152, 64, 38, juce::Justification::centredLeft);
    g.drawText ("FREEZE", freezeSwitch.getX() - 20, freezeSwitch.getBottom() + 2, freezeSwitch.getWidth() + 40, 18, juce::Justification::centred);
    g.setFont (wp::font (12.0f, false, 0.12f));
    g.drawText ("Holds the tail forever as a pad", freezeJewel.getRight() + 10, freezeSwitch.getY() + 18, 200, 20, juce::Justification::centredLeft);
}

void VerbEditor::resized()
{
    mixKnob->setBounds (70, 146, 240, 292);
    presetBox.setBounds (486, 152, 220, 38);
    nameBox.setBounds (714, 152, 160, 38);
    saveButton.setBounds (882, 152, 78, 38);
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (420 + (i % 4) * 150, 220 + (i / 4) * 160, 90, 132);
    freezeSwitch.setBounds (70, 466, 58, 58);
    freezeJewel.setBounds (136, 482, 26, 26);
}
