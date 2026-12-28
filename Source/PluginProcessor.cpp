#include "PluginProcessor.h"
#include "PluginEditor.h"
#if CORE396_FACTORY_PRESETS
 #include "FactoryPresets.h"
#endif

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;

core396::Config FreeBassProcessor::makeConfig()
{
    core396::Config c;
    c.pluginName = "FreeBass";
    c.stateTag = "FREEBASS";             // v0.1's state tag: its sessions open
    c.numModules = 1;                    // one module: the FreeBass engine. Stages: D in front, C+B+A after
    c.grStages = { "Limiter" };          // the path limiter on the generated bass (-3 dBFS ceiling)
    c.ioInFooter = false;                // FreeBass has its own Gain; the Core's INPUT / OUTPUT / P-P stay at unity
    c.meterInFooter = false;             // the Core's LEVEL meter stands next to Gain in FreeBass's panel (Core 0.8.3)
    // locked sound (RENAISSANCE): no oversampling and no filter stages unless the user (or The Core's ECO OS) asks
    c.defaultEcoOversampling = false;
    c.defaultOsLive = 0;
    c.defaultOsRender = 0;
    c.defaultFilter = 0;

    using B = core396::Config::DiagramBlock;
    c.diagram = { { {}, {}, B::filter },
                  { "BASS GEN", "upward comp + harmonics (REN / WARM)", B::module, {} },
                  { "LIMITER", "-3 dBFS, generated bass", B::module, {} },
                  { "ORIG BASS", "original lows below Freq", B::module, ID::orig },
                  { "GAIN", "out gain + 0 dBFS clip", B::module, {} },
                  { {}, {}, B::filter } };

    c.about.tagline = "Psychoacoustic bass enhancer, modelled on Waves Renaissance Bass";
    c.about.notes = "Model v0.2: a structured model of R Bass (crossover at Freq, an upward compressor, a fundamental "
                    "and a harmonic branch scaled to Freq, a -3 dBFS limiter on the generated bass, the output clip), "
                    "fitted on R Bass captures and on real music rendered at 96 kHz. PROFILE: RENAISSANCE = that model, "
                    "locked. WARM (v0.3) = the harmonic shaper swapped for the IRON transformer from Phatt-Y: thick, "
                    "round, saturating most on the lowest notes; Intensity also drives the iron. HOT comes next. "
                    "Part of the Ecosystem; pairs with Free Rider.";
   #if CORE396_FACTORY_PRESETS
    c.factoryPresets = core396::factoryPresetsFromBinaryData (FactoryPresets::namedResourceList, FactoryPresets::namedResourceListSize,
                                                              FactoryPresets::getNamedResource);
   #endif
    return c;
}

juce::AudioProcessorValueTreeState::ParameterLayout FreeBassProcessor::createLayout()
{
    auto dbAttr = juce::AudioParameterFloatAttributes().withLabel ("dB")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); });
    auto hzAttr = juce::AudioParameterFloatAttributes().withLabel ("Hz")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); });

    // Freq: 32..256 Hz in 1 Hz steps, log-shaped knob (centre ~ 90 Hz), like R Bass.
    juce::NormalisableRange<float> freqRange (32.f, 256.f, 1.f);
    freqRange.setSkewForCentre (90.5f);

    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<APF> (juce::ParameterID { ID::freq, 1 },      "Frequency", freqRange, 80.f, hzAttr));
    l.add (std::make_unique<APF> (juce::ParameterID { ID::intensity, 1 }, "Intensity", juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, dbAttr));
    l.add (std::make_unique<APF> (juce::ParameterID { ID::gain, 1 },      "Out Gain",  juce::NormalisableRange<float> (-30.f, 0.f, 0.1f), 0.f, dbAttr));
    l.add (std::make_unique<APB> (juce::ParameterID { ID::orig, 1 },      "Original Bass", false,
                                  juce::AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool v, int) { return v ? juce::String ("In") : juce::String ("Out"); })));
    // v0.3: all three profiles are in the list from the start, so automation and sessions keep their meaning when
    // HOT arrives (until then HOT plays RENAISSANCE)
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ID::profile, 1 }, "Profile",
                                                         juce::StringArray { "Renaissance", "Warm", "Hot" }, 0));
    return l;
}

FreeBassProcessor::FreeBassProcessor() : CoreProcessor (makeConfig(), createLayout())
{
    core396::palette() = ui::corePalette();   // the Core's parts (top bar, footer, credits) in FreeBass's colours
    freqParam      = apvts.getRawParameterValue (ID::freq);
    intensityParam = apvts.getRawParameterValue (ID::intensity);
    gainParam      = apvts.getRawParameterValue (ID::gain);
    origParam      = apvts.getRawParameterValue (ID::orig);
    profileParam   = apvts.getRawParameterValue (ID::profile);
}

juce::AudioProcessorEditor* FreeBassProcessor::createEditor()
{
    return new core396::ScalableEditor (*this, std::make_unique<FreeBassPanel> (*this));
}

// ------------------------------------------------------------------------------------------ engine
void FreeBassCoreEngine::prepare (double baseRate, int factor, int, int)
{
    engine.prepare (baseRate * factor);
}

void FreeBassCoreEngine::update()
{
    settings.freqHz      = proc.freqParam->load();
    settings.intensityDb = proc.intensityParam->load();
    settings.gainDb      = proc.gainParam->load();
    settings.origIn      = proc.origParam->load() > 0.5f;
    settings.profile     = juce::roundToInt (proc.profileParam->load());
}

void FreeBassCoreEngine::process (double* const* ch, int nc, int n, core396::StageFilters& f)
{
    nc = juce::jlimit (1, 2, nc);
    for (int c = 0; c < nc; ++c)                              // stage D, in front of the module
        for (int i = 0; i < n; ++i) ch[c][i] = f.stage (c, 0, ch[c][i]);
    float* gr = grTrace (0, 0);
    engine.process (ch, nc, n, settings, &proc.telemetry, gr);
    if (nc > 1 && gr != nullptr)                              // linked: the same reduction on both channels
        if (float* gr1 = grTrace (0, 1)) std::copy (gr, gr + n, gr1);
    for (int c = 0; c < nc; ++c)                              // stage C+B+A, after the module
        for (int i = 0; i < n; ++i) ch[c][i] = f.stage (c, 1, ch[c][i]);
}

#if ! FREEBASS_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FreeBassProcessor(); }
#endif
