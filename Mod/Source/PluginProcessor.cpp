#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using APC = juce::AudioParameterChoice;
using NR  = juce::NormalisableRange<float>;

static NR skewed (float lo, float hi, float centre)
{
    NR r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

static juce::String fmt (float v, const char* unit, int dec) { return juce::String (v, dec) + unit; }

juce::AudioProcessorValueTreeState::ParameterLayout WildPonyProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto attrs = [] (const char* unit, int dec)
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit, dec] (float v, int) { return fmt (v, unit, dec); });
    };
    auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); });

    p.push_back (std::make_unique<APB> (juce::ParameterID { "vb_on", 1 }, "Wobble On", true));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "vb_rate", 1 }, "Wobble Rate", skewed (0.1f, 12.0f, 3.0f), 5.5f, attrs (" Hz", 1)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "vb_depth", 1 }, "Wobble Depth", NR (0.0f, 1.0f), 0.45f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "vb_rise", 1 }, "Wobble Rise", skewed (0.0f, 3.0f, 0.75f), 0.0f, attrs (" s", 2)));
    p.push_back (std::make_unique<APB> (juce::ParameterID { "vb_latch", 1 }, "Wobble Latch", true));
    p.push_back (std::make_unique<APB> (juce::ParameterID { "vb_hold", 1 }, "Wobble Hold", false));

    p.push_back (std::make_unique<APB> (juce::ParameterID { "ch_on", 1 }, "Shimmer Ride On", true));
    p.push_back (std::make_unique<APC> (juce::ParameterID { "ch_mode", 1 }, "Shimmer Ride Mode", juce::StringArray { "Chorus", "Flanger", "Pitch mod" }, 0));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "ch_speed", 1 }, "Shimmer Ride Speed", skewed (0.05f, 8.0f, 1.2f), 0.8f, attrs (" Hz", 2)));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "ch_width", 1 }, "Shimmer Ride Width", NR (0.0f, 1.0f), 0.6f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "ch_delay", 1 }, "Shimmer Ride Delay", NR (0.0f, 1.0f), 0.4f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "ch_int", 1 }, "Shimmer Ride Intensity", NR (0.0f, 1.0f), 0.3f, pct));
    return { p.begin(), p.end() };
}

WildPonyProcessor::WildPonyProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WildPonyMod", createLayout())
{
    apvts.state.setProperty ("preset0", wobblePresets()[0].name, nullptr);
    apvts.state.setProperty ("preset1", shimmerPresets()[0].name, nullptr);
}

bool WildPonyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

WildPonyParams WildPonyProcessor::readParams() const
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    WildPonyParams p;
    p.vbOn = f ("vb_on") > 0.5f; p.vbLatch = f ("vb_latch") > 0.5f; p.vbHold = f ("vb_hold") > 0.5f;
    p.vbRate = f ("vb_rate"); p.vbDepth = f ("vb_depth"); p.vbRise = f ("vb_rise");
    p.chOn = f ("ch_on") > 0.5f; p.chMode = (int) f ("ch_mode");
    p.chSpeed = f ("ch_speed"); p.chWidth = f ("ch_width"); p.chDelay = f ("ch_delay"); p.chInt = f ("ch_int");
    return p;
}

void WildPonyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    scratch.setSize (2, juce::jmax (1, samplesPerBlock));
    dsp.setParams (readParams());
    dsp.prepare (sampleRate);
}

void WildPonyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    dsp.setParams (readParams());
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    if (n == 0 || outCh == 0) return;

    // Copy input first: we write in place.
    auto& in = scratch;
    in.setSize (2, n, false, false, true);   // no allocation unless the host sends a bigger block than promised
    in.copyFrom (0, 0, buffer, 0, 0, n);
    in.copyFrom (1, 0, buffer, inCh > 1 ? 1 : 0, 0, n);

    dsp.process (in.getReadPointer (0), in.getReadPointer (1),
                 buffer.getWritePointer (0), outCh > 1 ? buffer.getWritePointer (1) : nullptr, n);
}

// ---------- state ----------
void WildPonyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void WildPonyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ---------- presets ----------
const juce::StringArray& WildPonyProcessor::sideKeys (int side)
{
    static const juce::StringArray vb { "vb_rate", "vb_depth", "vb_rise", "vb_latch" };
    static const juce::StringArray ch { "ch_mode", "ch_speed", "ch_width", "ch_delay", "ch_int" };
    return side == 0 ? vb : ch;
}

void WildPonyProcessor::applyValues (const std::vector<std::pair<juce::String, float>>& values)
{
    for (auto& [id, v] : values)
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
}

void WildPonyProcessor::applyFactory (int side, int index)
{
    const auto& list = side == 0 ? wobblePresets() : shimmerPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    applyValues (list[(size_t) index].values);
    setPresetName (side, list[(size_t) index].name);
}

juce::File WildPonyProcessor::userPresetFolder (int side) const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Wild Pony").getChildFile ("Mod Presets")
        .getChildFile (side == 0 ? "Wobble" : "Shimmer Ride");
}

juce::Array<juce::File> WildPonyProcessor::userPresets (int side) const
{
    auto files = userPresetFolder (side).findChildFiles (juce::File::findFiles, false, "*.wppreset");
    files.sort();
    return files;
}

bool WildPonyProcessor::saveUserPreset (int side, const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    juce::XmlElement xml ("WildPonyPreset");
    xml.setAttribute ("side", side == 0 ? "Wobble" : "Shimmer Ride");
    xml.setAttribute ("name", name.trim());
    for (auto& id : sideKeys (side))
        xml.setAttribute (id, (double) apvts.getRawParameterValue (id)->load());
    auto folder = userPresetFolder (side);
    folder.createDirectory();
    const bool ok = xml.writeTo (folder.getChildFile (clean + ".wppreset"));
    if (ok) setPresetName (side, name.trim());
    return ok;
}

bool WildPonyProcessor::loadUserPreset (int side, const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("WildPonyPreset")) return false;
    std::vector<std::pair<juce::String, float>> values;
    for (auto& id : sideKeys (side))
        if (xml->hasAttribute (id))
            values.push_back ({ id, (float) xml->getDoubleAttribute (id) });
    applyValues (values);
    setPresetName (side, xml->getStringAttribute ("name", file.getFileNameWithoutExtension()));
    return true;
}

juce::String WildPonyProcessor::getPresetName (int side) const { return apvts.state.getProperty ("preset" + juce::String (side)).toString(); }
void WildPonyProcessor::setPresetName (int side, const juce::String& name) { apvts.state.setProperty ("preset" + juce::String (side), name, nullptr); }

juce::AudioProcessorEditor* WildPonyProcessor::createEditor() { return new WildPonyEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WildPonyProcessor(); }
