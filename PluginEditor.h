#pragma once
#include "PluginProcessor.h"

// Dark graphite look with orange accents
class SoftLnF : public juce::LookAndFeel_V4
{
public:
    SoftLnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
};

// A rotary knob with a title above and a value below
class KnobComp : public juce::Component
{
public:
    KnobComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& title);
    void resized() override;

private:
    juce::Label title;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// A drop-down with a small title above
class ChoiceComp : public juce::Component
{
public:
    ChoiceComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, const juce::String& title);
    void resized() override;

private:
    juce::Label title;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// Live picture of the clipping curve, including softness / asymmetry, with the current signal peak
class TransferDisplay : public juce::Component
{
public:
    TransferDisplay (SoftClipProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;

private:
    SoftClipProcessor& proc;
};

// Input / clipper / output level bars
class MeterPanel : public juce::Component
{
public:
    MeterPanel (SoftClipProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void tick();

private:
    void bar (juce::Graphics&, juce::Rectangle<float> r, const juce::String& name, float norm, float marker, juce::Colour c);

    SoftClipProcessor& proc;
    float inDb = -90.f, outDb = -90.f, clipV = 0.f;
    float inHold = -90.f, outHold = -90.f;
};

class SoftClipEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SoftClipEditor (SoftClipProcessor&);
    ~SoftClipEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Group
    {
        juce::String title;
        juce::Rectangle<float> r; // in reference coordinates
    };

    SoftClipProcessor& proc;
    SoftLnF lnf;

    TransferDisplay display { proc };
    MeterPanel meters { proc };
    juce::ComboBox presetBox;

    // knobs
    KnobComp input, drive, thresh, soft, asym, prehp, prelp, tone, postlp, lowfreq, lowamt, middrive, sidedrive, width, ceiling, output, mix;
    ChoiceComp curve, mode, os;
    juce::ToggleButton autoBtn { "AUTO GAIN" }, deltaBtn { "DELTA" }, dcBtn { "DC BLOCK" }, bypassBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAtt, deltaAtt, dcAtt, bypassAtt;

    std::vector<Group> groups;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoftClipEditor)
};
