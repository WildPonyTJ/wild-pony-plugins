#include "PluginEditor.h"

namespace
{
    constexpr int kKnob = 90, kKnobH = 132, kKnobGap = 20;

    void setParam (juce::AudioProcessorValueTreeState& s, const char* id, float realValue)
    {
        if (auto* p = s.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (realValue));
            p->endChangeGesture();
        }
    }
    float getParam (juce::AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue (id)->load(); }
}

// ================= SidePanel =================
SidePanel::SidePanel (WildPonyProcessor& p, int s)
    : proc (p), side (s),
      accent (s == 0 ? wp::rust : wp::teal), glow (s == 0 ? wp::glowRust : wp::glowTeal),
      title (s == 0 ? "Wobble" : "Shimmer Ride"),
      subtitle (s == 0 ? "Pitch vibrato" : "Stereo chorus / flanger"),
      jewel (s == 0 ? wp::glowRust : wp::glowTeal)
{
    auto& st = proc.apvts;
    addAndMakeVisible (jewel);

    // presets
    presetBox.setTitle (title + " preset");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id <= 100) proc.applyFactory (side, id - 1);
        else if (id > 100 && juce::isPositiveAndBelow (id - 101, userFiles.size())) proc.loadUserPreset (side, userFiles[id - 101]);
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
        if (proc.saveUserPreset (side, name)) { nameBox.clear(); rebuildPresetMenu(); }
    };
    addAndMakeVisible (saveButton);
    rebuildPresetMenu();

    // knobs
    if (side == 0)
    {
        knobs.add (new wp::Knob (st, "vb_rate", "Rate", accent));
        knobs.add (new wp::Knob (st, "vb_depth", "Depth", accent));
        knobs.add (new wp::Knob (st, "vb_rise", "Rise", accent));
    }
    else
    {
        knobs.add (new wp::Knob (st, "ch_speed", "Speed", accent));
        knobs.add (new wp::Knob (st, "ch_width", "Width", accent));
        knobs.add (new wp::Knob (st, "ch_delay", "Delay", accent));
        knobs.add (new wp::Knob (st, "ch_int", "Intensity", accent));
    }
    for (auto* k : knobs) { k->slider.onDragStart = [this] { markEdited(); }; addAndMakeVisible (k); }

    // stompswitch
    stomp.setTitle (title + " on/off");
    stompAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, side == 0 ? "vb_on" : "ch_on", stomp);
    addAndMakeVisible (stomp);

    // mode buttons
    const juce::StringArray modes = side == 0 ? juce::StringArray { "Latch", "Unlatch" } : juce::StringArray { "Chorus", "Flanger", "Pitch mod" };
    for (int i = 0; i < modes.size(); ++i)
    {
        auto* b = modeButtons.add (new juce::TextButton (modes[i]));
        b->setRadioGroupId (side == 0 ? 11 : 12);
        b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < modes.size() - 1 ? juce::Button::ConnectedOnRight : 0));
        b->onClick = [this, i]
        {
            if (side == 0) setParam (proc.apvts, "vb_latch", i == 0 ? 1.0f : 0.0f);
            else           setParam (proc.apvts, "ch_mode", (float) i);
            markEdited();
        };
        addAndMakeVisible (b);
    }

    if (side == 0)
    {
        holdButton.getProperties().set ("momentary", true);
        holdButton.getProperties().set ("onColour", (juce::int64) wp::rust.getARGB());
        holdButton.onStateChange = [this]
        {
            const bool down = holdButton.isDown();
            if (down != (getParam (proc.apvts, "vb_hold") > 0.5f)) setParam (proc.apvts, "vb_hold", down ? 1.0f : 0.0f);
        };
        addAndMakeVisible (holdButton);
    }
    refresh();
}

void SidePanel::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& factory = side == 0 ? wobblePresets() : shimmerPresets();
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < (int) factory.size(); ++i) presetBox.addItem (factory[(size_t) i].name, i + 1);
    userFiles = proc.userPresets (side);
    if (! userFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("Yours");
        for (int i = 0; i < userFiles.size(); ++i) presetBox.addItem (userFiles[i].getFileNameWithoutExtension(), 101 + i);
    }
    lastPresetName = "\x01";   // force refresh() to redraw the label
}

void SidePanel::markEdited() { proc.setPresetName (side, {}); }

void SidePanel::refresh()
{
    auto& st = proc.apvts;
    const auto name = proc.getPresetName (side);
    if (name != lastPresetName)
    {
        lastPresetName = name;
        presetBox.setText (name.isEmpty() ? "(edited)" : name, juce::dontSendNotification);
    }
    if (side == 0)
    {
        const bool latch = getParam (st, "vb_latch") > 0.5f;
        modeButtons[0]->setToggleState (latch, juce::dontSendNotification);
        modeButtons[1]->setToggleState (! latch, juce::dontSendNotification);
        holdButton.setEnabled (! latch);
        holdButton.setAlpha (latch ? 0.45f : 1.0f);
        jewel.setLit (getParam (st, "vb_on") > 0.5f && (latch || getParam (st, "vb_hold") > 0.5f));
    }
    else
    {
        const int mode = (int) getParam (st, "ch_mode");
        for (int i = 0; i < modeButtons.size(); ++i) modeButtons[i]->setToggleState (i == mode, juce::dontSendNotification);
        jewel.setLit (getParam (st, "ch_on") > 0.5f);
    }
}

void SidePanel::paint (juce::Graphics& g)
{
    g.setColour (wp::ink);
    g.setFont (wp::font (21.0f, false, 0.24f));
    g.drawText (title.toUpperCase(), 0, 0, getWidth() - 40, 28, juce::Justification::centredLeft);
    g.setColour (wp::soft);
    g.setFont (wp::font (13.0f, false, 0.2f));
    g.drawText (subtitle.toUpperCase(), 0, 30, getWidth() - 40, 18, juce::Justification::centredLeft);
    g.drawText ("PRESET", 0, 64, 64, 38, juce::Justification::centredLeft);
    g.drawText ("ON / OFF", 0, stomp.getBottom() + 2, stomp.getRight() + stomp.getX(), 18, juce::Justification::centred);
}

void SidePanel::resized()
{
    jewel.setBounds (getWidth() - 30, 2, 26, 26);
    presetBox.setBounds (66, 64, 170, 38);
    nameBox.setBounds (244, 64, 126, 38);
    saveButton.setBounds (378, 64, getWidth() - 378, 38);
    for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (i * (kKnob + kKnobGap), 124, kKnob, kKnobH);
    const int y = 282;
    stomp.setBounds (8, y - 10, 58, 58);
    int x = 82;
    for (auto* b : modeButtons) { const int w = b->getButtonText().length() > 7 ? 104 : 88; b->setBounds (x, y, w, 38); x += w; }
    if (side == 0) holdButton.setBounds (x + 14, y, 150, 38);
}

// ================= Editor =================
WildPonyEditor::WildPonyEditor (WildPonyProcessor& p)
    : AudioProcessorEditor (&p), wobble (p, 0), shimmer (p, 1)
{
    setLookAndFeel (&look);
    wordmark = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize);
    addAndMakeVisible (wobble);
    addAndMakeVisible (shimmer);
    setSize (1000, 560);
    startTimerHz (20);
}

WildPonyEditor::~WildPonyEditor() { setLookAndFeel (nullptr); }

void WildPonyEditor::paint (juce::Graphics& g)
{
    wp::faceplate (g, getLocalBounds());
    const float h = 52.0f, w = h * (float) wordmark.getWidth() / (float) wordmark.getHeight();
    g.setOpacity (1.0f);
    g.drawImage (wordmark, { 40.0f, 40.0f, w, h }, juce::RectanglePlacement::stretchToFit);
    g.setColour (wp::soft);
    g.setFont (wp::font (13.0f, false, 0.32f));
    g.drawText ("MOD  /  VIBRATO + STEREO CHORUS", getWidth() - 440, 66, 400, 20, juce::Justification::centredRight);
    wp::groove (g, 40.0f, 122.0f, (float) getWidth() - 40.0f, 122.0f);
    wp::groove (g, 500.0f, 152.0f, 500.0f, (float) getHeight() - 40.0f);
}

void WildPonyEditor::resized()
{
    wobble.setBounds (40, 152, 440, 360);
    shimmer.setBounds (520, 152, 440, 360);
}

void WildPonyEditor::timerCallback()
{
    wobble.refresh();
    shimmer.refresh();
}
