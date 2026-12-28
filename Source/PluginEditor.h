// FreeBass's own panel (the v0.1 look) with the 396 Core parts around it: presets and A/B, ECO, the 396 logo as
// POWER, the credits (click the name), and the Core footer (MIX, meters, FILTER / OVERSAMPLE / RENDER, DELTA).
// The window around it is core396::ScalableEditor (resizable).
#pragma once
#include "PluginProcessor.h"

namespace ui
{
    // Ecosystem palette (shared with Free Rider)
    const juce::Colour bg     { 0xff15171b };
    const juce::Colour panel  { 0xff1e2127 };
    const juce::Colour edge   { 0xff2c3038 };
    const juce::Colour text   { 0xffc9ced6 };
    const juce::Colour dim    { 0xff6c737e };
    const juce::Colour bass   { 0xff3ec7a5 };   // processed bass / harmonics
    const juce::Colour accent { 0xffe8a33d };   // Freq
    const juce::Colour clip   { 0xffe5484d };
    // the 396 Core parts (top bar, footer, credits) in the same colours
    core396::Palette corePalette();
}

// FreeBass's knobs, faders and buttons; everything else (menus, the Core's controls) as 396 Core draws it
class FreeBassLookAndFeel : public core396::CoreLookAndFeel
{
public:
    FreeBassLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

// Row of mutually exclusive buttons bound to a choice/bool parameter (index = value).
class ChoiceButtons : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceButtons (juce::RangedAudioParameter&, juce::StringArray labels, juce::Colour onColour);
    void resized() override;
private:
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment attachment;
};

// Vertical peak meter in dBFS with optional gain-reduction marker.
class Meter : public juce::Component
{
public:
    Meter (juce::Colour c) : colour (c) {}
    void setLevel (float linPeak);
    void setGr (float db) { if (std::abs (db - grDb) > 0.05f) { grDb = db; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::Colour colour;
    float dispDb = -100.f, holdDb = -100.f, grDb = 0.f;
    int holdTicks = 0;
};

class FreeBassPanel : public juce::Component, private juce::Timer
{
public:
    explicit FreeBassPanel (FreeBassProcessor&);
    ~FreeBassPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr int kWidth = 600, kHeight = 624, kTop = 94;

private:
    void showProfile();
    void timerCallback() override;

    FreeBassProcessor& proc;
    FreeBassLookAndFeel lnf;
    juce::TooltipWindow tips { this, 600 };
    core396::CreditsHotspot nameSpot;     // click the name or version: credits, info, diagram
    core396::PresetBar presetBar;
    core396::EcoButton ecoButton;
    core396::PowerLogo power;             // the 396 logo = POWER
    juce::Slider freq, intensity, gain;
    juce::AudioProcessorValueTreeState::SliderAttachment freqAtt, intensityAtt, gainAtt;
    ChoiceButtons orig;
    juce::TextButton modeRen { "REN" }, modeWarm { "WARM" }, modeHot { "HOT" };   // harmonic profiles; WARM and HOT come later
    Meter harmMeter { ui::bass };
    core396::VerticalLevelMeters levels;   // the Core's metering (PEAK RMS LUFS GR GON OSC), standing next to Gain
    core396::CoreFooter footer;
    bool clipShown = false;
    juce::Rectangle<int> nameArea, freqPanel, harmPanel, outPanel, clipArea, modeArea, origArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreeBassPanel)
};
