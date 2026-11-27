#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using NR  = juce::NormalisableRange<float>;

const std::vector<VerbPreset>& verbPresets()
{
    // character: 0 Modern, 1 80s, 2 70s
    static const std::vector<VerbPreset> p {
        { "Traveler Hall",     { {"character",0},{"mix",.42f},{"pre",40},{"size",.75f},{"decay",9},{"damp",.5f},{"bass",.5f},{"lowcut",160},{"density",.5f},{"mod",.35f},{"wander",.4f},{"gravity",0},{"shimmer",0},{"width",1.2f} } },
        { "Lexicon Hall 80s",  { {"character",1},{"mix",.4f},{"pre",30},{"size",.7f},{"decay",5.5f},{"damp",.45f},{"bass",.72f},{"lowcut",90},{"density",.75f},{"mod",.2f},{"wander",.85f},{"gravity",0},{"shimmer",0},{"width",1.25f} } },
        { "Vintage Plate 70s", { {"character",2},{"mix",.35f},{"pre",10},{"size",.35f},{"decay",2.8f},{"damp",.35f},{"bass",.4f},{"lowcut",150},{"density",.9f},{"mod",.15f},{"wander",.6f},{"gravity",0},{"shimmer",0},{"width",1.1f} } },
        { "Concert Wave 80s",  { {"character",1},{"mix",.48f},{"pre",55},{"size",.8f},{"decay",11},{"damp",.55f},{"bass",.65f},{"lowcut",120},{"density",.6f},{"mod",.3f},{"wander",.75f},{"gravity",0},{"shimmer",0},{"width",1.35f} } },
        { "Black Hole",        { {"character",0},{"mix",.7f},{"pre",20},{"size",1},{"decay",40},{"damp",.5f},{"bass",.55f},{"lowcut",200},{"density",.8f},{"mod",.5f},{"wander",.7f},{"gravity",.35f},{"shimmer",0},{"width",1.5f} } },
        { "Gravity Swell",     { {"character",0},{"mix",.6f},{"pre",0},{"size",.9f},{"decay",16},{"damp",.45f},{"bass",.5f},{"lowcut",220},{"density",.7f},{"mod",.4f},{"wander",.6f},{"gravity",.9f},{"shimmer",0},{"width",1.4f} } },
        { "Event Horizon",     { {"character",1},{"mix",.75f},{"pre",0},{"size",1},{"decay",60},{"damp",.6f},{"bass",.6f},{"lowcut",250},{"density",.85f},{"mod",.55f},{"wander",.8f},{"gravity",.6f},{"shimmer",.3f},{"width",1.55f} } },
        { "Shimmer Sky",       { {"character",0},{"mix",.6f},{"pre",60},{"size",.9f},{"decay",18},{"damp",.35f},{"bass",.5f},{"lowcut",300},{"density",.5f},{"mod",.45f},{"wander",.4f},{"gravity",.2f},{"shimmer",.7f},{"width",1.3f} } },
        { "Endless Pad",       { {"character",0},{"mix",.75f},{"pre",10},{"size",1},{"decay",45},{"damp",.55f},{"bass",.5f},{"lowcut",200},{"density",.7f},{"mod",.6f},{"wander",.6f},{"gravity",.3f},{"shimmer",.15f},{"width",1.4f} } },
        { "Close Room",        { {"character",0},{"mix",.25f},{"pre",5},{"size",.2f},{"decay",1.2f},{"damp",.6f},{"bass",.5f},{"lowcut",120},{"density",.6f},{"mod",.15f},{"wander",.2f},{"gravity",0},{"shimmer",0},{"width",.9f} } },
    };
    return p;
}

static NR skewed (float lo, float hi, float centre) { NR r (lo, hi); r.setSkewForCentre (centre); return r; }

juce::AudioProcessorValueTreeState::ParameterLayout VerbProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto txt = [] (std::function<juce::String (float)> f) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); }); };
    auto pct = txt ([] (float v) { return juce::String (juce::roundToInt (v * 100.0f)); });

    p.push_back (std::make_unique<APF> (juce::ParameterID { "mix", 1 }, "Mix", NR (0.0f, 1.0f), 0.42f, txt ([] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "pre", 1 }, "Pre-delay", skewed (0.0f, 400.0f, 60.0f), 40.0f, txt ([] (float v) { return juce::String (juce::roundToInt (v)) + " ms"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "size", 1 }, "Size", NR (0.0f, 1.0f), 0.75f, txt ([] (float v) { return v > 0.75f ? "Space " + juce::String (juce::roundToInt ((v - 0.75f) * 400.0f)) + "%" : juce::String (juce::roundToInt (v * 100.0f)); })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "decay", 1 }, "Decay", skewed (0.4f, 60.0f, 6.0f), 9.0f, txt ([] (float v) { return v < 10.0f ? juce::String (v, 1) + " s" : juce::String (juce::roundToInt (v)) + " s"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "damp", 1 }, "Darkness", NR (0.0f, 1.0f), 0.5f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "bass", 1 }, "Bass Decay", NR (0.0f, 1.0f), 0.5f, txt ([] (float v) { return juce::String (0.5f * std::pow (4.0f, v), 2) + "x"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "lowcut", 1 }, "Low Cut", skewed (20.0f, 800.0f, 150.0f), 160.0f, txt ([] (float v) { return juce::String (juce::roundToInt (v)) + " Hz"; })));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "density", 1 }, "Density", NR (0.0f, 1.0f), 0.5f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "mod", 1 }, "Motion", NR (0.0f, 1.0f), 0.35f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "wander", 1 }, "Wander", NR (0.0f, 1.0f), 0.4f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "gravity", 1 }, "Gravity", NR (0.0f, 1.0f), 0.0f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "shimmer", 1 }, "Shimmer", NR (0.0f, 1.0f), 0.0f, pct));
    p.push_back (std::make_unique<APF> (juce::ParameterID { "width", 1 }, "Width", NR (0.0f, 1.6f), 1.2f, txt ([] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "character", 1 }, "Character", juce::StringArray { "Modern", "80s", "70s" }, 0));
    p.push_back (std::make_unique<APB> (juce::ParameterID { "freeze", 1 }, "Freeze", false));
    return { p.begin(), p.end() };
}

VerbProcessor::VerbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WildPonyVerb", createLayout())
{
    apvts.state.setProperty ("preset", verbPresets()[0].name, nullptr);
}

bool VerbProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

VerbParams VerbProcessor::readParams() const
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    VerbParams p;
    p.mix = f ("mix"); p.pre = f ("pre"); p.size = f ("size"); p.decay = f ("decay"); p.damp = f ("damp");
    p.lowcut = f ("lowcut"); p.mod = f ("mod"); p.shimmer = f ("shimmer"); p.width = f ("width");
    p.bass = f ("bass"); p.density = f ("density"); p.wander = f ("wander"); p.gravity = f ("gravity");
    p.character = (int) f ("character");
    p.freeze = f ("freeze") > 0.5f;
    return p;
}

void VerbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    scratch.setSize (2, juce::jmax (1, samplesPerBlock));
    dsp.prepare (sampleRate);
    dsp.setParams (readParams());
}

void VerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    dsp.setParams (readParams());
    const int n = buffer.getNumSamples();
    const int inCh = getTotalNumInputChannels(), outCh = getTotalNumOutputChannels();
    if (n == 0 || outCh == 0) return;
    scratch.setSize (2, n, false, false, true);
    scratch.copyFrom (0, 0, buffer, 0, 0, n);
    scratch.copyFrom (1, 0, buffer, inCh > 1 ? 1 : 0, 0, n);
    dsp.process (scratch.getReadPointer (0), scratch.getReadPointer (1),
                 buffer.getWritePointer (0), outCh > 1 ? buffer.getWritePointer (1) : nullptr, n);
}

void VerbProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void VerbProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

const juce::StringArray& VerbProcessor::presetKeys()
{
    static const juce::StringArray k { "character", "mix", "pre", "size", "decay", "damp", "bass", "lowcut", "density", "mod", "wander", "gravity", "shimmer", "width" };
    return k;
}

void VerbProcessor::applyValues (const std::vector<std::pair<juce::String, float>>& values)
{
    for (auto& [id, v] : values)
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
}

void VerbProcessor::applyFactory (int index)
{
    const auto& list = verbPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    applyValues (list[(size_t) index].values);
    setPresetName (list[(size_t) index].name);
}

juce::File VerbProcessor::userPresetFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Wild Pony").getChildFile ("Verb Presets");
}

juce::Array<juce::File> VerbProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.wppreset");
    files.sort();
    return files;
}

bool VerbProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    juce::XmlElement xml ("WildPonyPreset");
    xml.setAttribute ("plugin", "Verb");
    xml.setAttribute ("name", name.trim());
    for (auto& id : presetKeys()) xml.setAttribute (id, (double) apvts.getRawParameterValue (id)->load());
    auto folder = userPresetFolder();
    folder.createDirectory();
    const bool ok = xml.writeTo (folder.getChildFile (clean + ".wppreset"));
    if (ok) setPresetName (name.trim());
    return ok;
}

bool VerbProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("WildPonyPreset")) return false;
    std::vector<std::pair<juce::String, float>> values;
    for (auto& id : presetKeys())
        if (xml->hasAttribute (id)) values.push_back ({ id, (float) xml->getDoubleAttribute (id) });
    applyValues (values);
    setPresetName (xml->getStringAttribute ("name", file.getFileNameWithoutExtension()));
    return true;
}

juce::String VerbProcessor::getPresetName() const { return apvts.state.getProperty ("preset").toString(); }
void VerbProcessor::setPresetName (const juce::String& name) { apvts.state.setProperty ("preset", name, nullptr); }

juce::AudioProcessorEditor* VerbProcessor::createEditor() { return new VerbEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VerbProcessor(); }
