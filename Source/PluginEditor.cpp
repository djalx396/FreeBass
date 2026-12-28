#include "PluginEditor.h"

using namespace juce;

static Font uiFont (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

core396::Palette ui::corePalette()
{
    core396::Palette p;
    p.bg = ui::bg;                 p.bar = Colour (0xff1a1d22);   p.panel = ui::panel;     p.border = ui::edge;
    p.segEdge = Colour (0xff3a3f48);
    p.cream = ui::text;            p.label = Colour (0xffb4bac3); p.sub = Colour (0xff8a919c); p.dim = ui::dim;
    p.off = Colour (0xff50565f);
    p.accent = ui::accent;         p.onAccent = ui::bg;
    p.knob = Colour (0xff262a31);  p.knobEdge = Colour (0xff3a3f48);
    p.inBar = Colour (0xff8a919c); p.red = ui::clip;              p.green = ui::bass;      p.well = Colour (0xff101216);
    return p;
}

//==============================================================================
FreeBassLookAndFeel::FreeBassLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, ui::text);
    setColour (Slider::textBoxOutlineColourId, ui::edge);
    setColour (Slider::textBoxBackgroundColourId, ui::bg);
    setColour (Label::textColourId, ui::text);
    setColour (TextButton::buttonColourId, ui::panel.brighter (0.05f));
    setColour (TextButton::textColourOffId, ui::dim);
    setColour (TextButton::textColourOnId, Colours::black);
}

void FreeBassLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&)
{
    auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6);
    const float d = jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (d, d);
    const auto c = r.getCentre();
    const float rad = d * 0.5f, ang = a0 + pos * (a1 - a0);

    Path bgArc; bgArc.addCentredArc (c.x, c.y, rad - 3, rad - 3, 0, a0, a1, true);
    g.setColour (ui::edge); g.strokePath (bgArc, PathStrokeType (5.f, PathStrokeType::curved, PathStrokeType::rounded));
    Path valArc; valArc.addCentredArc (c.x, c.y, rad - 3, rad - 3, 0, a0, ang, true);
    g.setColour (ui::accent); g.strokePath (valArc, PathStrokeType (5.f, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (ui::panel.brighter (0.12f)); g.fillEllipse (r.reduced (11));
    g.setColour (ui::edge); g.drawEllipse (r.reduced (11), 1.f);
    Path ptr; ptr.addRoundedRectangle (-2.f, -(rad - 14), 4.f, rad * 0.42f, 2.f);
    g.setColour (ui::text); g.fillPath (ptr, AffineTransform::rotation (ang).translated (c.x, c.y));
}

void FreeBassLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                            Slider::SliderStyle style, Slider& s)
{
    if (style == Slider::LinearHorizontal)
    {
        // Frequency: a horizontal track, filled in the Freq colour up to the cap
        const float cy = (float) y + (float) h * 0.5f;
        g.setColour (ui::bg); g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3);
        g.setColour (ui::edge); g.drawRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3, 1);
        g.setColour (ui::accent); g.fillRoundedRectangle ((float) x, cy - 3, juce::jmax (0.f, pos - (float) x), 6, 3);
        auto cap = Rectangle<float> (pos - 9, cy - 14, 18, 28);
        g.setColour (ui::panel.brighter (0.25f)); g.fillRoundedRectangle (cap, 3);
        g.setColour (ui::text); g.fillRect (pos - 0.75f, cap.getY() + 5, 1.5f, cap.getHeight() - 10);
        return;
    }
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (ui::bg); g.fillRoundedRectangle (cx - 3, (float) y, 6, (float) h, 3);
    g.setColour (ui::edge); g.drawRoundedRectangle (cx - 3, (float) y, 6, (float) h, 3, 1);
    // 0 dB tick
    const float zeroY = (float) y + (float) h * (1.f - (float) s.valueToProportionOfLength (0.0));
    g.setColour (ui::dim); g.fillRect (cx - 10, zeroY - 0.5f, 20.f, 1.f);
    auto cap = Rectangle<float> (cx - 18, pos - 9, 36, 18);
    g.setColour (ui::panel.brighter (0.25f)); g.fillRoundedRectangle (cap, 3);
    g.setColour (ui::text); g.fillRect (cap.getX() + 4, pos - 0.75f, cap.getWidth() - 8, 1.5f);
}

void FreeBassLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1);
    const bool on = b.getToggleState();
    Colour c = on ? b.findColour (TextButton::buttonOnColourId) : ui::panel.brighter (0.06f);
    if (over && ! on) c = c.brighter (0.08f);
    if (down) c = c.darker (0.1f);
    g.setColour (c); g.fillRoundedRectangle (r, 4);
    g.setColour (on ? c.brighter (0.2f) : ui::edge); g.drawRoundedRectangle (r, 4, 1);
}

//==============================================================================
ChoiceButtons::ChoiceButtons (RangedAudioParameter& p, StringArray labels, Colour onColour)
    : attachment (p, [this] (float v)
      {
          const int sel = roundToInt (v);
          for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == sel, dontSendNotification);
      })
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new TextButton (labels[i]));
        b->setColour (TextButton::buttonOnColourId, onColour);
        b->onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int w = r.getWidth() / jmax (1, buttons.size());
    for (auto* b : buttons) b->setBounds (r.removeFromLeft (w).reduced (2, 0));
}

//==============================================================================
static constexpr float kMeterLo = -48.f;

void Meter::setLevel (float lin)
{
    const float db = lin > 1e-6f ? 20.f * std::log10 (lin) : -100.f;
    dispDb = db > dispDb ? db : jmax (db, dispDb - 1.2f);
    if (db >= holdDb) { holdDb = db; holdTicks = 45; }
    else if (--holdTicks <= 0) holdDb = jmax (dispDb, holdDb - 0.8f);
    repaint();
}

void Meter::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (ui::bg); g.fillRoundedRectangle (b, 3);
    auto inner = b.reduced (3);
    auto yOf = [&] (float db) { return inner.getBottom() - (jlimit (kMeterLo, 0.f, db) - kMeterLo) / -kMeterLo * inner.getHeight(); };
    if (dispDb > kMeterLo)
    {
        auto bar = inner.withTop (yOf (dispDb));
        g.setColour (dispDb > -0.1f ? ui::clip : colour); g.fillRoundedRectangle (bar, 2);
    }
    if (holdDb > kMeterLo) { g.setColour (ui::text); g.fillRect (inner.getX(), yOf (holdDb) - 1.f, inner.getWidth(), 2.f); }
    if (grDb < -0.1f)
    {
        // limiter gain reduction, drawn from the top
        const float h = jmin (1.f, -grDb / 12.f) * inner.getHeight();
        g.setColour (ui::accent.withAlpha (0.85f)); g.fillRect (inner.getRight() - 3.f, inner.getY(), 3.f, h);
    }
    g.setColour (ui::edge);
    for (int db = 0; db >= (int) kMeterLo; db -= 12) g.fillRect (inner.getX(), yOf ((float) db), 4.f, 1.f);
}

//==============================================================================
FreeBassPanel::FreeBassPanel (FreeBassProcessor& p)
    : proc (p), nameSpot (p), presetBar (p), ecoButton (p), power (p, core396::PowerLogo::Style::led (ui::bass)),
      freqAtt (p.apvts, ID::freq, freq), intensityAtt (p.apvts, ID::intensity, intensity), gainAtt (p.apvts, ID::gain, gain),
      orig (*p.apvts.getParameter (ID::orig), { "OUT", "IN" }, ui::bass),
      levels (p, false, false, 12), footer (p)
{
    setLookAndFeel (&lnf);

    freq.setSliderStyle (Slider::LinearHorizontal);
    freq.setTextBoxStyle (Slider::TextBoxRight, false, 66, 22);
    freq.setTextValueSuffix (" Hz");
    freq.setDoubleClickReturnValue (true, 80.0);
    freq.setTooltip ("Frequency: the crossover. Below it the original bass is replaced by the generated one; the harmonics are tuned to it");
    addAndMakeVisible (freq);

    for (auto* s : { &intensity, &gain })
    {
        s->setSliderStyle (Slider::LinearVertical);
        s->setTextBoxStyle (Slider::TextBoxBelow, false, 70, 22);
        s->setTextValueSuffix (" dB");
        s->setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (*s);
    }
    intensity.setTooltip ("Intensity: level of the generated bass. Its -3 dBFS limiter works harder above about +6 dB");
    gain.setTooltip ("Gain: output level, before the 0 dBFS clip");
    orig.setTooltip ("Original Bass: OUT = only the generated bass below Freq, IN = the original lows as well");
    for (auto* c : std::initializer_list<Component*> { &orig, &harmMeter, &levels, &nameSpot, &presetBar, &ecoButton, &power, &footer })
        addAndMakeVisible (c);
    // harmonic profiles: RENAISSANCE (the R Bass match) now; WARM and HOT are being made
    for (auto* b : { &modeRen, &modeWarm, &modeHot })
    {
        b->setColour (TextButton::buttonOnColourId, ui::bass);
        b->setClickingTogglesState (false);
        addAndMakeVisible (*b);
    }
    modeRen.setTooltip ("RENAISSANCE: the R Bass harmonics (model v0.2, locked)");
    modeWarm.setTooltip ("WARM: the IRON transformer from Phatt-Y in place of R Bass's harmonic shaper. Thick and round, "
                         "saturates most on the lowest notes; Intensity drives the iron harder too");
    modeHot.setTooltip ("HOT: Screamer-style growl with a mid push. Coming in the next version");
    modeHot.setEnabled (false);
    auto pick = [this] (int v)
    {
        auto& prm = proc.param (ID::profile);
        prm.beginChangeGesture();
        prm.setValueNotifyingHost (prm.convertTo0to1 ((float) v));
        prm.endChangeGesture();
    };
    modeRen.onClick  = [pick] { pick (0); };
    modeWarm.onClick = [pick] { pick (1); };
    showProfile();
    nameSpot.linkLogo (power);
    nameSpot.setTooltip ("FreeBass: credits, information and the block diagram");

    setSize (kWidth, kHeight);
    startTimerHz (30);
}

FreeBassPanel::~FreeBassPanel() { setLookAndFeel (nullptr); }

void FreeBassPanel::paint (Graphics& g)
{
    g.fillAll (ui::bg);
    // header: the name (click: credits), the Ecosystem line
    g.setFont (uiFont (20.f, true)); g.setColour (ui::text);
    g.drawText ("FreeBass", nameArea.withHeight (26), Justification::centredLeft);
    g.setFont (uiFont (11.f)); g.setColour (ui::dim);
    g.drawText (String ("THE ECOSYSTEM  |  v") + JucePlugin_VersionString, nameArea.withTrimmedTop (26), Justification::centredLeft);
    g.setColour (ui::edge); g.fillRect (0, kTop, getWidth(), 1);

    for (auto r : { freqPanel, harmPanel, outPanel })
    {
        g.setColour (ui::panel); g.fillRoundedRectangle (r.toFloat(), 6);
    }
    g.setFont (uiFont (11.f, true)); g.setColour (ui::dim);
    g.drawText ("PROFILE", modeArea.withHeight (14).translated (0, -18), Justification::centredLeft);
    g.drawText ("FREQUENCY", freq.getBounds().withHeight (14).translated (0, -18), Justification::centredLeft);
    g.drawText ("ORIGINAL BASS", origArea.withHeight (14).translated (0, -18), Justification::centred);
    g.drawText ("INTENSITY", harmPanel.withHeight (24).translated (0, 6), Justification::centred);
    g.drawText ("GAIN", Rectangle<int> (gain.getX(), outPanel.getY() + 6, gain.getWidth(), 24), Justification::centred);

    g.setFont (uiFont (10.f)); g.setColour (ui::dim);
    g.drawText ("HARMONICS", Rectangle<int> (harmMeter.getX() - 40, harmMeter.getBottom() + 4, harmMeter.getWidth() + 80, 14), Justification::centred);

    // clip LED (click to reset)
    g.setColour (clipShown ? ui::clip : ui::edge);
    g.fillEllipse (clipArea.toFloat().reduced (2));
    g.setColour (ui::dim);
    g.drawText ("CLIP", clipArea.translated (-34, 0).withWidth (32), Justification::centredRight);
}

void FreeBassPanel::resized()
{
    using core396::EcoButton; using core396::PresetBar; using core396::CoreFooter;
    const int W = getWidth();
    // row 1: the name (credits), ECO, the 396 logo (POWER); row 2: presets and A/B
    power.setBounds (W - 16 - 100, 6, 100, 40);
    ecoButton.setBounds (power.getX() - 10 - EcoButton::kPreferredWidth, 11, EcoButton::kPreferredWidth, EcoButton::kHeight);
    nameArea = { 16, 6, ecoButton.getX() - 26, 42 };
    nameSpot.setBounds (nameArea.withWidth (110).withHeight (28));
    presetBar.setBounds (16, 54, W - 32, PresetBar::kHeight);

    const int footerH = CoreFooter::heightFor (proc.config());
    auto r = getLocalBounds().withTrimmedTop (kTop + 10).withTrimmedBottom (footerH + 10).reduced (12, 0);

    // the Frequency row: PROFILE (REN WARM HOT) | FREQUENCY | ORIGINAL BASS
    freqPanel = r.removeFromTop (74);
    r.removeFromTop (10);
    auto fr = freqPanel.reduced (12, 0).withTrimmedTop (30).withHeight (30);
    modeArea = fr.removeFromLeft (156);
    {
        auto m = modeArea;
        const int bw = m.getWidth() / 3;
        modeRen.setBounds (m.removeFromLeft (bw).reduced (2, 2));
        modeWarm.setBounds (m.removeFromLeft (bw).reduced (2, 2));
        modeHot.setBounds (m.reduced (2, 2));
    }
    origArea = fr.removeFromRight (104);
    orig.setBounds (origArea.reduced (0, 2));
    fr.removeFromLeft (16); fr.removeFromRight (16);
    freq.setBounds (fr);

    // INTENSITY (fader + HARMONICS) | GAIN (fader + the Core's LEVEL meter)
    harmPanel = r.removeFromLeft (196);
    r.removeFromLeft (10);
    outPanel = r;
    {
        auto a = harmPanel.reduced (12).withTrimmedTop (22);
        auto meterCol = a.removeFromRight (40);
        intensity.setBounds (a);
        harmMeter.setBounds (meterCol.withTrimmedBottom (40).withTrimmedTop (4).withSizeKeepingCentre (22, meterCol.getHeight() - 44));
    }
    {
        auto a = outPanel.reduced (12);
        auto fader = a.removeFromLeft (86).withTrimmedTop (22);
        gain.setBounds (fader);
        a.removeFromLeft (8);
        levels.setBounds (a.withTrimmedTop (18));
    }
    clipArea = Rectangle<int> (outPanel.getRight() - 26, outPanel.getY() + 8, 14, 14);
    footer.setBounds (0, getHeight() - footerH, W, footerH);
}

void FreeBassPanel::mouseDown (const MouseEvent& e)
{
    if (clipArea.expanded (30, 4).contains (e.getPosition()))
    {
        proc.telemetry.clipped.store (false);
        clipShown = false;
        repaint (clipArea.expanded (40, 4));
    }
}

void FreeBassPanel::showProfile()
{
    const int p = juce::roundToInt (proc.profileParam->load());
    modeRen.setToggleState (p != 1, juce::dontSendNotification);       // HOT (not built yet) plays RENAISSANCE
    modeWarm.setToggleState (p == 1, juce::dontSendNotification);
    modeHot.setToggleState (false, juce::dontSendNotification);
}

void FreeBassPanel::timerCallback()
{
    showProfile();
    harmMeter.setLevel (proc.telemetry.harmPeak.exchange (0.f));
    harmMeter.setGr (proc.telemetry.limGrDb.load());
    const bool c = proc.telemetry.clipped.load();
    if (c != clipShown) { clipShown = c; repaint (clipArea.expanded (40, 4)); }
}
