#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // real units; everything else = default
};

const std::vector<FactoryPreset>& presets()
{
    static const std::vector<FactoryPreset> p = {
        { "Default", {} },
        { "Gentle Glue", { { "drive", 4.f }, { "thresh", -8.f }, { "soft", 1.f }, { "curve", 4.f }, { "auto", 1.f }, { "os", 2.f } } },
        { "Warm Round", { { "drive", 7.f }, { "thresh", -10.f }, { "curve", 0.f }, { "asym", 0.25f }, { "tone", -1.5f }, { "auto", 1.f }, { "os", 2.f } } },
        { "Loud Master", { { "drive", 9.f }, { "thresh", -6.f }, { "curve", 5.f }, { "ceiling", -0.3f }, { "auto", 1.f }, { "os", 3.f }, { "lowamt", 0.5f }, { "lowfreq", 100.f } } },
        { "Drum Bus", { { "drive", 8.f }, { "thresh", -9.f }, { "curve", 2.f }, { "soft", 0.7f }, { "auto", 1.f }, { "lowamt", 0.8f }, { "lowfreq", 90.f }, { "os", 2.f } } },
        { "Bass Rounder", { { "drive", 10.f }, { "thresh", -12.f }, { "curve", 1.f }, { "prehp", 30.f }, { "postlp", 9000.f }, { "mode", 1.f }, { "sidedrive", -12.f }, { "auto", 1.f }, { "os", 2.f } } },
        { "Vocal Warmth", { { "drive", 5.f }, { "thresh", -10.f }, { "curve", 3.f }, { "asym", 0.35f }, { "tone", 1.f }, { "mix", 0.6f }, { "auto", 1.f }, { "os", 2.f } } },
        { "Hard Ceiling", { { "drive", 6.f }, { "thresh", -3.f }, { "soft", 0.f }, { "curve", 7.f }, { "ceiling", -0.5f }, { "os", 4.f } } },
        { "Wide Squash", { { "drive", 12.f }, { "thresh", -14.f }, { "curve", 6.f }, { "mode", 1.f }, { "sidedrive", 3.f }, { "width", 1.4f }, { "auto", 1.f }, { "os", 3.f } } },
    };
    return p;
}
} // namespace

// ---------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout SoftClipProcessor::createLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using A = AudioParameterFloatAttributes;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto db = [&] (const char* id, const char* name, float lo, float hi, float def)
    { layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def, A().withLabel ("dB"))); };
    auto hz = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 1.f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, r, def, A().withLabel ("Hz")));
    };
    auto pct = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        layout.add (std::make_unique<F> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.001f), def,
                                         A().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.f)) + " %"; })));
    };
    auto flag = [&] (const char* id, const char* name, bool def)
    { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    db ("input", "Input", -24.f, 24.f, 0.f);
    db ("drive", "Drive", 0.f, 30.f, 0.f);
    db ("thresh", "Threshold", -30.f, 0.f, -6.f);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "curve", 1 }, "Curve",
                                                        StringArray (curveNames()[0], curveNames()[1], curveNames()[2], curveNames()[3],
                                                                     curveNames()[4], curveNames()[5], curveNames()[6], curveNames()[7]), 0));
    pct ("soft", "Softness", 0.f, 1.f, 1.f);
    pct ("asym", "Asymmetry", -1.f, 1.f, 0.f);
    hz ("prehp", "Pre High-pass", 20.f, 500.f, 20.f);
    hz ("prelp", "Pre Low-pass", 1000.f, 20000.f, 20000.f);
    db ("tone", "Tone", -6.f, 6.f, 0.f);
    hz ("postlp", "Post Low-pass", 1000.f, 20000.f, 20000.f);
    hz ("lowfreq", "Bass Split", 40.f, 400.f, 120.f);
    pct ("lowamt", "Bass Protect", 0.f, 1.f, 0.f);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray ("Stereo", "Mid/Side"), 0));
    db ("middrive", "Mid Drive", -12.f, 12.f, 0.f);
    db ("sidedrive", "Side Drive", -12.f, 12.f, 0.f);
    pct ("width", "Width", 0.f, 2.f, 1.f);
    db ("ceiling", "Ceiling", -12.f, 0.f, -0.1f);
    db ("output", "Output", -24.f, 24.f, 0.f);
    pct ("mix", "Mix", 0.f, 1.f, 1.f);
    flag ("auto", "Auto Gain", false);
    flag ("delta", "Delta", false);
    flag ("dc", "DC Block", true);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "os", 1 }, "Oversampling", StringArray ("Off", "2x", "4x", "8x", "16x"), 2));
    flag ("bypass", "Bypass", false);
    return layout;
}

// ---------------------------------------------------------------------------
SoftClipProcessor::SoftClipProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
}

bool SoftClipProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
           && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SoftClipProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block);
    reportedLatency = -1;
}

ClipSettings SoftClipProcessor::readSettings() const
{
    ClipSettings s;
    s.inputDb = raw ("input");
    s.driveDb = raw ("drive");
    s.thresholdDb = raw ("thresh");
    s.curve = juce::roundToInt (raw ("curve"));
    s.softness = raw ("soft");
    s.asym = raw ("asym");
    s.preHp = raw ("prehp");
    s.preLp = raw ("prelp");
    s.toneDb = raw ("tone");
    s.postLp = raw ("postlp");
    s.lowFreq = raw ("lowfreq");
    s.lowAmount = raw ("lowamt");
    s.mode = juce::roundToInt (raw ("mode"));
    s.midDb = raw ("middrive");
    s.sideDb = raw ("sidedrive");
    s.width = raw ("width");
    s.ceilingDb = raw ("ceiling");
    s.outputDb = raw ("output");
    s.mix = raw ("mix");
    s.autoGain = raw ("auto") > 0.5f;
    s.delta = raw ("delta") > 0.5f;
    s.dcBlock = raw ("dc") > 0.5f;
    s.oversample = juce::roundToInt (raw ("os"));
    s.bypass = raw ("bypass") > 0.5f;
    return s;
}

void SoftClipProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2)
        return;

    const auto s = readSettings();
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(), s);

    if (engine.getLatencySamples() != reportedLatency)
    {
        reportedLatency = engine.getLatencySamples();
        setLatencySamples (reportedLatency);
    }
}

// ---------------------------------------------------------------------------
int SoftClipProcessor::getNumPrograms()
{
    return (int) presets().size();
}

const juce::String SoftClipProcessor::getProgramName (int index)
{
    return presets()[(size_t) juce::jlimit (0, (int) presets().size() - 1, index)].name;
}

void SoftClipProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, (int) presets().size() - 1, index);
    currentProgram = index;

    // everything back to default first, then the preset's own values
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp != bypassParam)
                rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& kv : presets()[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
}

void SoftClipProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void SoftClipProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, (int) presets().size() - 1, (int) vt.getProperty ("program", 0));
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* SoftClipProcessor::createEditor()
{
    return new SoftClipEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SoftClipProcessor();
}
