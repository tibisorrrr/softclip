#include "PluginEditor.h"

namespace
{
using juce::Colour;
using juce::Graphics;
using juce::Rectangle;

const Colour kBg (0xff17191e);
const Colour kPanel (0xff23262d);
const Colour kPanelEdge (0xff343843);
const Colour kAccent (0xffff8a2a);
const Colour kAccent2 (0xff39d0c0);
const Colour kText (0xffe8eaf0);
const Colour kDim (0xff8b91a0);

constexpr float kRefW = 1100.f, kRefH = 690.f;
constexpr float kPi = juce::MathConstants<float>::pi;
} // namespace

// ===========================================================================
// Look and feel
// ===========================================================================
SoftLnF::SoftLnF()
{
    setColour (juce::Slider::textBoxTextColourId, kText);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, kText);
    setColour (juce::ComboBox::backgroundColourId, Colour (0xff2c303a));
    setColour (juce::ComboBox::textColourId, kText);
    setColour (juce::ComboBox::outlineColourId, kPanelEdge);
    setColour (juce::ComboBox::arrowColourId, kAccent);
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff22252c));
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

juce::Font SoftLnF::getComboBoxFont (juce::ComboBox& b)
{
    return juce::Font (juce::FontOptions (juce::jmin (16.f, (float) b.getHeight() * 0.5f), juce::Font::bold));
}

juce::Font SoftLnF::getLabelFont (juce::Label& l)
{
    return juce::Font (juce::FontOptions (l.getFont().getHeight(), juce::Font::bold));
}

void SoftLnF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();

    // body
    g.setColour (Colour (0xff0e0f12));
    g.fillEllipse (Rectangle<float> (r * 2.f, r * 2.f).withCentre (c).translated (0.f, 2.f));
    g.setGradientFill (juce::ColourGradient (Colour (0xff3a3e49), c.x, c.y - r, Colour (0xff22252c), c.x, c.y + r, false));
    g.fillEllipse (Rectangle<float> (r * 2.f, r * 2.f).withCentre (c));

    // value arc
    const float ar = r * 0.86f;
    const float ang = a0 + (a1 - a0) * pos;
    juce::Path track, val;
    track.addCentredArc (c.x, c.y, ar, ar, 0.f, a0, a1, true);
    g.setColour (Colour (0xff12141a));
    g.strokePath (track, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // arcs start at the middle for bipolar parameters
    const auto range = s.getRange();
    const bool bipolar = range.getStart() < 0.0 && range.getEnd() > 0.0 && std::abs (range.getStart() + range.getEnd()) < 1e-6 + 0.01 * range.getLength();
    const float from = bipolar ? a0 + (a1 - a0) * 0.5f : a0;
    val.addCentredArc (c.x, c.y, ar, ar, 0.f, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (s.isEnabled() ? kAccent : kDim);
    g.strokePath (val, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // pointer
    g.setColour (kText);
    const juce::Point<float> p1 (c.x + r * 0.30f * std::sin (ang), c.y - r * 0.30f * std::cos (ang));
    const juce::Point<float> p2 (c.x + r * 0.68f * std::sin (ang), c.y - r * 0.68f * std::cos (ang));
    g.drawLine (juce::Line<float> (p1, p2), r * 0.09f);
}

void SoftLnF::drawToggleButton (Graphics& g, juce::ToggleButton& b, bool hl, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.f);
    const bool on = b.getToggleState();
    g.setColour (on ? kAccent : Colour (0xff2c303a));
    g.fillRoundedRectangle (r, r.getHeight() * 0.3f);
    g.setColour (hl ? kAccent.brighter (0.3f) : kPanelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.3f, 1.5f);
    g.setColour (on ? juce::Colours::black : kText);
    g.setFont (juce::Font (juce::FontOptions (r.getHeight() * 0.42f, juce::Font::bold)));
    g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
}

void SoftLnF::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (r, 6.f, 1.5f);
    juce::Path arrow;
    const float ax = r.getRight() - 16.f, ay = r.getCentreY();
    arrow.addTriangle (ax - 5.f, ay - 3.f, ax + 5.f, ay - 3.f, ax, ay + 4.f);
    g.setColour (kAccent);
    g.fillPath (arrow);
}

// ===========================================================================
// KnobComp / ChoiceComp
// ===========================================================================
KnobComp::KnobComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& t)
{
    title.setText (t, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (title);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setRotaryParameters (1.2f * kPi, 2.8f * kPi, true);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);

    // show the unit next to the value
    if (auto* p = apvts.getParameter (id))
    {
        slider.textFromValueFunction = [p] (double v)
        {
            const auto label = p->getLabel();
            return p->getText (p->convertTo0to1 ((float) v), 0) + (label.isNotEmpty() ? " " + label : juce::String());
        };
        slider.updateText();
    }
}

void KnobComp::resized()
{
    auto r = getLocalBounds();
    const int th = juce::jmax (12, (int) ((float) r.getHeight() * 0.11f));
    title.setFont (juce::Font (juce::FontOptions ((float) th * 0.9f, juce::Font::bold)));
    title.setBounds (r.removeFromTop (th));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (40, r.getWidth()), th + 2);
    slider.setBounds (r);
}

ChoiceComp::ChoiceComp (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& t)
{
    title.setText (t, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centredLeft);
    title.setColour (juce::Label::textColourId, kDim);
    addAndMakeVisible (title);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
        box.addItemList (p->choices, 1);
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, id, box);
}

void ChoiceComp::resized()
{
    auto r = getLocalBounds();
    const int th = juce::jmax (12, (int) ((float) r.getHeight() * 0.34f));
    title.setFont (juce::Font (juce::FontOptions ((float) th * 0.78f, juce::Font::bold)));
    title.setBounds (r.removeFromTop (th));
    box.setBounds (r);
}

// ===========================================================================
// TransferDisplay
// ===========================================================================
void TransferDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff101216));
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.5f);

    auto plot = r.reduced (r.getWidth() * 0.05f);
    const float range = 2.f;   // x: -2..+2 times the threshold
    const float yr = 1.5f;     // y: -1.5..+1.5
    auto mapX = [&] (float v) { return plot.getX() + (v + range) / (2.f * range) * plot.getWidth(); };
    auto mapY = [&] (float v) { return plot.getCentreY() - v / yr * plot.getHeight() * 0.5f; };

    // grid
    g.setColour (Colour (0xff22262e));
    for (int i = -2; i <= 2; ++i)
    {
        g.drawLine (mapX ((float) i), plot.getY(), mapX ((float) i), plot.getBottom(), i == 0 ? 1.6f : 1.f);
        if (i != -2 && i != 2)
            g.drawLine (plot.getX(), mapY ((float) i * 0.75f), plot.getRight(), mapY ((float) i * 0.75f), 1.f);
    }
    g.setColour (kPanelEdge);
    g.drawLine (plot.getX(), mapY (0.f), plot.getRight(), mapY (0.f), 1.6f);
    // threshold lines (v = +-1)
    g.setColour (kAccent2.withAlpha (0.35f));
    for (float s : { -1.f, 1.f })
    {
        g.drawLine (mapX (s), plot.getY(), mapX (s), plot.getBottom(), 1.f);
        g.drawLine (plot.getX(), mapY (s), plot.getRight(), mapY (s), 1.f);
    }

    const auto& ap = proc.apvts;
    const int curve = juce::roundToInt (ap.getRawParameterValue ("curve")->load());
    const float soft = ap.getRawParameterValue ("soft")->load();
    const float bias = ap.getRawParameterValue ("asym")->load() * 0.5f;
    const float offset = ClipperEngine::shape (curve, bias, soft);

    // reference: no processing
    juce::Path ref;
    ref.startNewSubPath (mapX (-range), mapY (-range));
    ref.lineTo (mapX (range), mapY (range));
    g.setColour (kDim.withAlpha (0.35f));
    float dash[2] = { 4.f, 5.f };
    juce::Path dashed;
    juce::PathStrokeType (1.f).createDashedStroke (dashed, ref, dash, 2);
    g.fillPath (dashed);

    // the curve
    juce::Path p;
    const int steps = 240;
    for (int i = 0; i <= steps; ++i)
    {
        const float v = -range + 2.f * range * (float) i / (float) steps;
        const float y = ClipperEngine::shape (curve, v + bias, soft) - offset;
        const juce::Point<float> pt (mapX (v), mapY (juce::jlimit (-yr, yr, y)));
        if (i == 0)
            p.startNewSubPath (pt);
        else
            p.lineTo (pt);
    }
    g.setColour (kAccent.withAlpha (0.25f));
    g.strokePath (p, juce::PathStrokeType (7.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (kAccent);
    g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // live signal peak
    const float live = juce::jmin (range, proc.engine.clipLevel.load());
    if (live > 0.02f)
    {
        const float y = ClipperEngine::shape (curve, live + bias, soft) - offset;
        const bool clipping = live > 1.f;
        for (float sgn : { -1.f, 1.f })
        {
            const float yy = ClipperEngine::shape (curve, sgn * live + bias, soft) - offset;
            (void) y;
            const juce::Point<float> pt (mapX (sgn * live), mapY (juce::jlimit (-yr, yr, yy)));
            g.setColour ((clipping ? juce::Colours::red : kAccent2).withAlpha (0.35f));
            g.fillEllipse (Rectangle<float> (16.f, 16.f).withCentre (pt));
            g.setColour (clipping ? juce::Colour (0xffff6a5a) : kAccent2);
            g.fillEllipse (Rectangle<float> (8.f, 8.f).withCentre (pt));
        }
    }

    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (10.f, r.getHeight() * 0.04f), juce::Font::bold)));
    g.drawText ("TRANSFER CURVE", r.reduced (10.f, 6.f), juce::Justification::topLeft, false);
    g.drawText ("input / threshold", r.reduced (10.f, 6.f), juce::Justification::bottomRight, false);
}

// ===========================================================================
// MeterPanel
// ===========================================================================
void MeterPanel::tick()
{
    auto toDb = [] (float lin) { return lin > 1e-5f ? 20.f * std::log10 (lin) : -100.f; };
    const float i = toDb (proc.engine.inPeak.load()), o = toDb (proc.engine.outPeak.load());
    inDb = i > inDb ? i : inDb - 1.8f;
    outDb = o > outDb ? o : outDb - 1.8f;
    clipV = juce::jmax (proc.engine.clipLevel.load(), clipV - 0.06f);
    inHold = juce::jmax (i, inHold - 0.25f);
    outHold = juce::jmax (o, outHold - 0.25f);
    repaint();
}

void MeterPanel::bar (Graphics& g, Rectangle<float> r, const juce::String& name, float norm, float marker, Colour c)
{
    auto label = r.removeFromLeft (r.getWidth() * 0.16f);
    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (r.getHeight() * 0.5f, juce::Font::bold)));
    g.drawText (name, label, juce::Justification::centredLeft, false);

    g.setColour (Colour (0xff101216));
    g.fillRoundedRectangle (r, r.getHeight() * 0.3f);
    auto fill = r.reduced (2.f);
    fill.setWidth (fill.getWidth() * juce::jlimit (0.f, 1.f, norm));
    g.setColour (c);
    g.fillRoundedRectangle (fill, fill.getHeight() * 0.3f);
    if (marker >= 0.f)
    {
        const float mx = r.getX() + 2.f + (r.getWidth() - 4.f) * juce::jlimit (0.f, 1.f, marker);
        g.setColour (kText);
        g.fillRect (mx - 1.f, r.getY() + 1.f, 2.f, r.getHeight() - 2.f);
    }
}

void MeterPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float rowH = r.getHeight() / 3.f;
    auto norm = [] (float db) { return (db + 60.f) / 60.f; };

    bar (g, r.removeFromTop (rowH).reduced (0.f, 4.f), "IN", norm (inDb), norm (inHold), inDb > -0.5f ? juce::Colour (0xffff6a5a) : kAccent2);
    // clipper drive: 0..2 times the threshold, the middle is the threshold itself
    bar (g, r.removeFromTop (rowH).reduced (0.f, 4.f), "CLIP", clipV / 2.f, 0.5f, clipV > 1.f ? kAccent : kAccent2.darker (0.2f));
    bar (g, r.removeFromTop (rowH).reduced (0.f, 4.f), "OUT", norm (outDb), norm (outHold), outDb > -0.5f ? juce::Colour (0xffff6a5a) : kAccent2);
}

// ===========================================================================
// Editor
// ===========================================================================
SoftClipEditor::SoftClipEditor (SoftClipProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p),
      input (p.apvts, "input", "INPUT"), drive (p.apvts, "drive", "DRIVE"), thresh (p.apvts, "thresh", "THRESHOLD"),
      soft (p.apvts, "soft", "SOFTNESS"), asym (p.apvts, "asym", "ASYMMETRY"),
      prehp (p.apvts, "prehp", "PRE HI-PASS"), prelp (p.apvts, "prelp", "PRE LO-PASS"), tone (p.apvts, "tone", "TONE"),
      postlp (p.apvts, "postlp", "POST LO-PASS"), lowfreq (p.apvts, "lowfreq", "SPLIT FREQ"), lowamt (p.apvts, "lowamt", "PROTECT"),
      middrive (p.apvts, "middrive", "MID DRIVE"), sidedrive (p.apvts, "sidedrive", "SIDE DRIVE"), width (p.apvts, "width", "WIDTH"),
      ceiling (p.apvts, "ceiling", "CEILING"), output (p.apvts, "output", "OUTPUT"), mix (p.apvts, "mix", "MIX"),
      curve (p.apvts, "curve", "CURVE"), mode (p.apvts, "mode", "MODE"), os (p.apvts, "os", "OVERSAMPLING")
{
    setLookAndFeel (&lnf);
    setResizable (true, true);
    setResizeLimits (770, 483, 2200, 1380);
    getConstrainer()->setFixedAspectRatio ((double) kRefW / (double) kRefH);
    setSize (1100, 690);

    for (auto* c : std::initializer_list<juce::Component*> { &display, &meters, &presetBox, &input, &drive, &thresh, &soft, &asym, &prehp, &prelp, &tone,
                                                             &postlp, &lowfreq, &lowamt, &middrive, &sidedrive, &width, &ceiling, &output, &mix,
                                                             &curve, &mode, &os, &autoBtn, &deltaBtn, &dcBtn, &bypassBtn })
        addAndMakeVisible (*c);

    autoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "auto", autoBtn);
    deltaAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "delta", deltaBtn);
    dcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "dc", dcBtn);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "bypass", bypassBtn);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };

    groups = { { "INPUT", { 380.f, 78.f, 290.f, 190.f } },   { "SHAPE", { 680.f, 78.f, 400.f, 190.f } },
               { "FILTERS", { 380.f, 278.f, 410.f, 190.f } }, { "BASS PROTECT", { 800.f, 278.f, 280.f, 190.f } },
               { "STEREO", { 380.f, 478.f, 400.f, 190.f } },  { "OUTPUT", { 790.f, 478.f, 290.f, 190.f } } };

    startTimerHz (30);
}

SoftClipEditor::~SoftClipEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SoftClipEditor::timerCallback()
{
    meters.tick();
    display.repaint();
    const int cur = proc.getCurrentProgram();
    if (presetBox.getSelectedItemIndex() != cur && ! presetBox.isPopupActive())
        presetBox.setSelectedItemIndex (cur, juce::dontSendNotification);
}

void SoftClipEditor::paint (Graphics& g)
{
    const float s = (float) getWidth() / kRefW;
    g.fillAll (kBg);

    // header
    g.setColour (kText);
    g.setFont (juce::Font (juce::FontOptions (38.f * s, juce::Font::bold)));
    g.drawText ("SOFT", Rectangle<float> (22.f * s, 12.f * s, 120.f * s, 50.f * s), juce::Justification::centredLeft, false);
    g.setColour (kAccent);
    g.drawText ("CLIP", Rectangle<float> (118.f * s, 12.f * s, 120.f * s, 50.f * s), juce::Justification::centredLeft, false);
    g.setColour (kDim);
    g.setFont (juce::Font (juce::FontOptions (13.f * s, juce::Font::bold)));
    g.drawText ("soft clipper", Rectangle<float> (232.f * s, 30.f * s, 160.f * s, 22.f * s), juce::Justification::centredLeft, false);
    g.drawText ("PRESET", Rectangle<float> (780.f * s, 14.f * s, 80.f * s, 18.f * s), juce::Justification::centredLeft, false);

    // groups
    for (const auto& gr : groups)
    {
        const auto r = Rectangle<float> (gr.r.getX() * s, gr.r.getY() * s, gr.r.getWidth() * s, gr.r.getHeight() * s);
        g.setColour (kPanel);
        g.fillRoundedRectangle (r, 12.f * s);
        g.setColour (kPanelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 12.f * s, 1.5f);
        g.setColour (kAccent);
        g.setFont (juce::Font (juce::FontOptions (12.f * s, juce::Font::bold)));
        g.drawText (gr.title, r.withTrimmedLeft (14.f * s).withHeight (24.f * s), juce::Justification::centredLeft, false);
    }

    // small panel behind the left-hand switches
    const auto lp = Rectangle<float> (20.f * s, 518.f * s, 340.f * s, 150.f * s);
    g.setColour (kPanel);
    g.fillRoundedRectangle (lp, 12.f * s);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (lp.reduced (0.5f), 12.f * s, 1.5f);
}

void SoftClipEditor::resized()
{
    const float s = (float) getWidth() / kRefW;
    auto sc = [s] (float x, float y, float w, float h) { return Rectangle<int> ((int) (x * s), (int) (y * s), (int) (w * s), (int) (h * s)); };

    presetBox.setBounds (sc (780.f, 34.f, 300.f, 30.f));
    display.setBounds (sc (20.f, 78.f, 340.f, 300.f));
    meters.setBounds (sc (20.f, 392.f, 340.f, 112.f));

    // switches + oversampling (left, bottom)
    os.setBounds (sc (34.f, 526.f, 312.f, 56.f));
    autoBtn.setBounds (sc (34.f, 592.f, 150.f, 32.f));
    deltaBtn.setBounds (sc (196.f, 592.f, 150.f, 32.f));
    dcBtn.setBounds (sc (34.f, 628.f, 150.f, 32.f));
    bypassBtn.setBounds (sc (196.f, 628.f, 150.f, 32.f));

    // knobs inside the groups (title strip is 28 high)
    auto row = [&] (const Group& gr, std::initializer_list<juce::Component*> comps, float firstW = 0.f)
    {
        const float x0 = gr.r.getX() + 8.f, y0 = gr.r.getY() + 30.f, h = gr.r.getHeight() - 38.f;
        float totalW = gr.r.getWidth() - 16.f - firstW;
        const int n = (int) comps.size() - (firstW > 0.f ? 1 : 0);
        const float w = totalW / (float) juce::jmax (1, n);
        float x = x0;
        int idx = 0;
        for (auto* c : comps)
        {
            if (idx == 0 && firstW > 0.f)
            {
                c->setBounds (sc (x, y0 + 40.f, firstW - 10.f, 50.f));
                x += firstW;
            }
            else
            {
                c->setBounds (sc (x, y0, w, h));
                x += w;
            }
            ++idx;
        }
    };

    row (groups[0], { &input, &drive, &thresh });
    row (groups[1], { &curve, &soft, &asym }, 140.f);
    row (groups[2], { &prehp, &prelp, &tone, &postlp });
    row (groups[3], { &lowfreq, &lowamt });
    row (groups[4], { &mode, &middrive, &sidedrive, &width }, 112.f);
    row (groups[5], { &ceiling, &output, &mix });
}
