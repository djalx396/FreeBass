// FreeBass v0.3 local tests (not built on GitHub): cmake -DFREEBASS_BUILD_TESTS=ON, then
//   FreeBassTests sound <dry.wav> <engine_dir>   plug-in (396 Core, defaults) = run_engine, bit for bit, all 5 null-test settings
//   FreeBassTests checks                          diagram, state (v0.1 sessions), latency, mono, block sizes
//   FreeBassTests render                          panel.png, panel_diagram.png, panel_credits.png (in the current folder)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <random>
#include <complex>

static int passes = 0, fails = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "ok" : "FAIL", what.toRawUTF8());
    (ok ? passes : fails)++;
}
static void setP (core396::CoreProcessor& p, const juce::String& id, float real)
{
    auto& prm = p.param (id);
    prm.setValueNotifyingHost (prm.convertTo0to1 (real));
}
static float getP (core396::CoreProcessor& p, const juce::String& id) { auto& prm = p.param (id); return prm.convertFrom0to1 (prm.getValue()); }
static void prepare (core396::CoreProcessor& p, double fs, int block, int ch = 2)
{
    p.setPlayConfigDetails (ch, ch, fs, block);
    p.prepareToPlay (fs, block);
}
static int latency (core396::CoreProcessor& p)
{
    for (int k = 0; k < 60 && p.getLatencySamples() != p.latencyNow.load(); ++k)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    return p.latencyNow.load();
}
static juce::AudioBuffer<float> readWav (const juce::File& f, double& fs)
{
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (new juce::FileInputStream (f), true));
    juce::AudioBuffer<float> b ((int) r->numChannels, (int) r->lengthInSamples);
    r->read (&b, 0, (int) r->lengthInSamples, 0, true, true);
    fs = r->sampleRate;
    return b;
}
// runs the whole buffer through the plug-in in blocks; returns the output (same channels)
static juce::AudioBuffer<float> run (core396::CoreProcessor& p, const juce::AudioBuffer<float>& in, int block)
{
    juce::AudioBuffer<float> out (in);
    juce::MidiBuffer midi;
    for (int s = 0; s < out.getNumSamples(); s += block)
    {
        const int n = juce::jmin (block, out.getNumSamples() - s);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), out.getNumChannels(), s, n);
        p.processBlock (view, midi);
    }
    return out;
}
static juce::AudioBuffer<float> withTail (const juce::AudioBuffer<float>& in, int extra)
{
    juce::AudioBuffer<float> b (in.getNumChannels(), in.getNumSamples() + extra);
    b.clear();
    for (int c = 0; c < in.getNumChannels(); ++c) b.copyFrom (c, 0, in, c, 0, in.getNumSamples());
    return b;
}
struct Setting { const char* name; float F, I; bool in; };
static const Setting kSettings[] = { { "S1_F080_I0_out", 80, 0, false }, { "S2_F090_I12_in", 90, 12, true },
                                     { "S3_F180_I12_out", 180, 12, false }, { "S4_F256_I6_out", 256, 6, false },
                                     { "S5_F060_I24_out", 60, 24, false } };

static void apply (FreeBassProcessor& p, const Setting& s)
{
    setP (p, ID::freq, s.F); setP (p, ID::intensity, s.I); setP (p, ID::gain, 0.f); setP (p, ID::orig, s.in ? 1.f : 0.f);
}

// ------------------------------------------------------------------------------------------ sound
static void testSound (const juce::File& dry, const juce::File& engDir, const juce::String& prefix)
{
    std::printf ("sound: plug-in on 396 Core (defaults) vs run_engine, %s\n", dry.getFullPathName().toRawUTF8());
    double fs = 0;
    auto in = readWav (dry, fs);
    for (const auto& s : kSettings)
    {
        FreeBassProcessor p;
        prepare (p, fs, 512, in.getNumChannels());
        apply (p, s);
        const int L = latency (p);
        auto out = run (p, withTail (in, L), 512);
        double efs = 0;
        auto eng = readWav (engDir.getChildFile (prefix + s.name + ".wav"), efs);
        const int n = juce::jmin (eng.getNumSamples(), out.getNumSamples() - L);
        int bad = 0; float worst = 0.f;
        for (int c = 0; c < eng.getNumChannels(); ++c)
            for (int i = 0; i < n; ++i)
            {
                const float a = out.getSample (juce::jmin (c, out.getNumChannels() - 1), i + L), b = eng.getSample (c, i);
                if (a != b) { ++bad; worst = juce::jmax (worst, std::abs (a - b)); }
            }
        check (worst < 1.0e-8f, juce::String (s.name) + ": latency " + juce::String (L) + " samples, " + juce::String (n)
                             + " samples x " + juce::String (eng.getNumChannels()) + " ch, differing " + juce::String (bad)
                             + " (worst " + juce::String (worst * 1.0e9, 3) + "e-9)");
    }
}

// ------------------------------------------------------------------------------------------ checks
static juce::AudioBuffer<float> noiseBass (double fs, int n, int ch, unsigned seed, float noise = 0.05f)
{
    std::mt19937 rng (seed); std::normal_distribution<float> nd (0.f, 1.f);
    juce::AudioBuffer<float> b (ch, n);
    for (int c = 0; c < ch; ++c)
        for (int i = 0; i < n; ++i)
        {
            const double t = i / fs;
            const float env = (float) (0.5 + 0.5 * std::sin (2 * M_PI * 1.3 * t));
            b.setSample (c, i, 0.4f * env * (float) std::sin (2 * M_PI * (55.0 + 3 * c) * t) + noise * nd (rng));
        }
    return b;
}

static void testChecks()
{
    std::printf ("checks\n");
    {
        FreeBassProcessor p;
        prepare (p, 96000, 512);
        check (p.diagramProblems().isEmpty(), "diagram: no problems (" + p.diagramProblems().joinIntoString ("; ") + ")");
        check (latency (p) == 128, "latency at 96 kHz = the Ecosystem's 128 samples (got " + juce::String (latency (p)) + ")");
        prepare (p, 48000, 512);
        check (latency (p) == 64, "latency at 48 kHz = 64 samples (got " + juce::String (latency (p)) + ")");
        check (p.effectiveFactor (false) == 1 && p.effectiveFactor (true) == 1, "oversampling OFF by default (live and render)");
        check (juce::roundToInt (getP (p, p.ids().filter)) == 0, "FILTER OFF by default");
        check (juce::roundToInt (getP (p, ID::freq)) == 80 && getP (p, ID::intensity) == 0.f && getP (p, ID::gain) == 0.f
               && getP (p, ID::orig) < 0.5f, "defaults: Freq 80 Hz, Intensity 0, Gain 0, Original Bass OUT");
        check (std::abs (getP (p, p.ids().mix) - 100.f) < 1e-3f, "MIX 100 % by default");
    }
    {   // a v0.1 session (the old plug-in's state: tag FREEBASS, four parameters, modelVersion v0)
        juce::String xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<FREEBASS modelVersion=\"v0\">"
                           "<PARAM id=\"freq\" value=\"120.0\"/><PARAM id=\"intensity\" value=\"6.5\"/>"
                           "<PARAM id=\"gain\" value=\"-3.0\"/><PARAM id=\"orig\" value=\"1.0\"/></FREEBASS>";
        juce::MemoryBlock mb;
        juce::AudioProcessor::copyXmlToBinary (*juce::parseXML (xml), mb);
        FreeBassProcessor p;
        p.setStateInformation (mb.getData(), (int) mb.getSize());
        check (juce::roundToInt (getP (p, ID::freq)) == 120 && std::abs (getP (p, ID::intensity) - 6.5f) < 1e-3f
               && std::abs (getP (p, ID::gain) + 3.f) < 1e-3f && getP (p, ID::orig) > 0.5f, "a v0.1 session opens with its settings");
        check (juce::roundToInt (getP (p, p.ids().filter)) == 0 && p.effectiveFactor (false) == 1,
               "a v0.1 session opens with FILTER OFF and no oversampling (its sound)");
        juce::MemoryBlock mb2; p.getStateInformation (mb2);
        FreeBassProcessor q; q.setStateInformation (mb2.getData(), (int) mb2.getSize());
        bool same = true;
        for (auto* prm : p.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            same = same && std::abs (r->getValue() - q.param (r->getParameterID()).getValue()) < 1e-6f;
        check (same, "state round trip: every parameter the same");
    }
    {   // block sizes: 37 vs 4096 samples give the same output
        const double fs = 96000;
        auto in = noiseBass (fs, 96000 * 2, 2, 7);
        juce::AudioBuffer<float> o[2];
        const int blocks[2] = { 37, 4096 };
        for (int k = 0; k < 2; ++k)
        {
            FreeBassProcessor p; prepare (p, fs, 4096); apply (p, kSettings[2]);
            o[k] = run (p, in, blocks[k]);
        }
        int bad = 0;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < in.getNumSamples(); ++i) bad += o[0].getSample (c, i) != o[1].getSample (c, i);
        check (bad == 0, "block size 37 vs 4096: identical (" + juce::String (bad) + " samples differ)");
    }
    {   // mono
        FreeBassProcessor p;
        juce::AudioProcessor::BusesLayout mono; mono.inputBuses.add (juce::AudioChannelSet::mono()); mono.outputBuses.add (juce::AudioChannelSet::mono());
        check (p.setBusesLayout (mono), "mono layout accepted");
        prepare (p, 48000, 512, 1); apply (p, kSettings[0]);
        auto out = run (p, noiseBass (48000, 48000, 1, 3), 512);
        float pk = 0.f; for (int i = 0; i < out.getNumSamples(); ++i) pk = juce::jmax (pk, std::abs (out.getSample (0, i)));
        check (pk > 0.05f && pk <= 1.f, "mono runs (peak " + juce::String (pk, 3) + ")");
    }
    {   // oversampling on (as The Core's ECO OS can set it): runs, and stays close to the 1x sound
        const double fs = 48000;
        auto in = noiseBass (fs, 48000 * 2, 2, 11, 0.f);          // bass only: the oversampling filters' top-octave phase is not the point
        FreeBassProcessor a; prepare (a, fs, 512); apply (a, kSettings[0]);
        FreeBassProcessor b; prepare (b, fs, 512); apply (b, kSettings[0]); setP (b, b.ids().osLive, 1.f);   // 2x
        auto oa = run (a, in, 512), ob = run (b, in, 512);
        double e = 0, r = 0;
        for (int i = 48000; i < in.getNumSamples(); ++i) { const double d = oa.getSample (0, i) - ob.getSample (0, i); e += d * d; r += (double) oa.getSample (0, i) * oa.getSample (0, i); }
        const double db = 10 * std::log10 (e / r + 1e-30);
        check (b.effectiveFactor (false) == 2 && db < -30.0, "2x oversampling runs; difference to 1x " + juce::String (db, 1) + " dB");
    }
    {   // DELTA with Intensity -24 and Orig In: only the generated bass differs from the input
        FreeBassProcessor p; prepare (p, 48000, 512); apply (p, kSettings[0]);
        p.delta = true;
        auto out = run (p, noiseBass (48000, 48000, 2, 5), 512);
        float pk = 0.f; for (int i = 4800; i < out.getNumSamples(); ++i) pk = juce::jmax (pk, std::abs (out.getSample (0, i)));
        check (pk > 0.01f, "DELTA plays what FreeBass changes (peak " + juce::String (pk, 3) + ")");
    }
    // ---- v0.3: PROFILE (RENAISSANCE / WARM / HOT)
    {
        FreeBassProcessor p;
        check (juce::roundToInt (getP (p, ID::profile)) == 0, "PROFILE: RENAISSANCE by default");
    }
    {   // a v0.2 session (no profile parameter) opens in RENAISSANCE
        juce::String xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<FREEBASS modelVersion=\"v0\">"
                           "<PARAM id=\"freq\" value=\"100.0\"/><PARAM id=\"intensity\" value=\"3\"/></FREEBASS>";
        juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary (*juce::parseXML (xml), mb);
        FreeBassProcessor p; p.setStateInformation (mb.getData(), (int) mb.getSize());
        check (juce::roundToInt (getP (p, ID::profile)) == 0, "an older session (no PROFILE) opens in RENAISSANCE");
    }
    auto runProfile = [] (int prof, float I, const juce::AudioBuffer<float>& in, int switchAt = -1, int to = 0)
    {
        FreeBassProcessor p; prepare (p, 96000, 256);
        setP (p, ID::intensity, I); setP (p, ID::profile, (float) prof);
        juce::AudioBuffer<float> out (in); juce::MidiBuffer midi;
        for (int s = 0; s < out.getNumSamples(); s += 256)
        {
            if (switchAt >= 0 && s >= switchAt && s < switchAt + 256) setP (p, ID::profile, (float) to);
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, s, juce::jmin (256, out.getNumSamples() - s));
            p.processBlock (view, midi);
        }
        return out;
    };
    {
        auto in = noiseBass (96000, 96000 * 2, 2, 11);
        auto ren = runProfile (0, 6.f, in), warm = runProfile (1, 6.f, in), hot = runProfile (2, 6.f, in);
        double dw = 0, dh = 0, e = 0;
        for (int i = 0; i < in.getNumSamples(); ++i)
        {
            const double r = ren.getSample (0, i);
            dw += std::pow (warm.getSample (0, i) - r, 2); dh += std::pow (hot.getSample (0, i) - r, 2); e += r * r;
        }
        check (dw / e > 1e-4, "WARM sounds different from RENAISSANCE (difference " + juce::String (10 * std::log10 (dw / e), 1) + " dB)");
        check (dh == 0.0, "HOT (not built yet) plays exactly RENAISSANCE");
        // level: WARM within 1.5 dB of RENAISSANCE on the same input
        double ew = 0; for (int i = 0; i < in.getNumSamples(); ++i) ew += std::pow (warm.getSample (0, i), 2);
        const double ldb = 10 * std::log10 (ew / e);
        check (std::abs (ldb) < 1.5, "WARM level-matched to RENAISSANCE (" + juce::String (ldb, 2) + " dB)");
    }
    {   // switching profiles while playing: no jump
        juce::AudioBuffer<float> in (2, 96000);
        for (int i = 0; i < 96000; ++i) { const float v = 0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * 50.0 * i / 96000); in.setSample (0, i, v); in.setSample (1, i, v); }
        auto steady = runProfile (0, 12.f, in), sw = runProfile (0, 12.f, in, 48000, 1);
        float jump = 0.f, ref = 0.f;
        for (int i = 40000; i < 60000; ++i) { jump = juce::jmax (jump, std::abs (sw.getSample (0, i) - sw.getSample (0, i - 1)));
                                              ref = juce::jmax (ref, std::abs (steady.getSample (0, i) - steady.getSample (0, i - 1))); }
        check (jump < 1.5f * ref + 1e-3f, "REN > WARM while playing: no click (largest step " + juce::String (jump, 4) + ", steady " + juce::String (ref, 4) + ")");
    }
    {   // WARM pushed hard: finite, inside 0 dBFS, not louder than RENAISSANCE
        juce::AudioBuffer<float> in (2, 96000);
        for (int i = 0; i < 96000; ++i) { const float v = (float) std::sin (2 * juce::MathConstants<double>::pi * 40.0 * i / 96000); in.setSample (0, i, v); in.setSample (1, i, v); }
        auto ren = runProfile (0, 24.f, in), warm = runProfile (1, 24.f, in);
        bool fin = true; double er = 0, ew = 0; float pk = 0.f;
        std::complex<double> fr = 0, fw = 0;
        for (int i = 48000; i < 96000; ++i) { const float w = warm.getSample (0, i); fin = fin && std::isfinite (w); pk = juce::jmax (pk, std::abs (w));
                                              ew += (double) w * w; er += std::pow ((double) ren.getSample (0, i), 2);
                                              const auto ph = std::polar (1.0, -2 * juce::MathConstants<double>::pi * 40.0 * i / 96000);
                                              fr += (double) ren.getSample (0, i) * ph; fw += (double) w * ph; }
        check (fin && pk <= 1.0f, "WARM at Intensity +24, 0 dBFS 40 Hz: finite, inside 0 dBFS (peak " + juce::String (pk, 3) + ")");
        const double fd = 20 * std::log10 (std::abs (fw) / std::abs (fr));
        check (fd < 0.5, "... its 40 Hz is not louder than RENAISSANCE's (" + juce::String (fd, 2) + " dB; all of it with the harmonics "
                         + juce::String (10 * std::log10 (ew / er), 2) + " dB)");
    }
}

// ------------------------------------------------------------------------------------------ render
static void writePng (const juce::Image& img, const char* name)
{
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (name));
    f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("  wrote %s\n", f.getFullPathName().toRawUTF8());
}
static void render()
{
    std::printf ("render\n");
    FreeBassProcessor p;
    prepare (p, 96000, 512);
    setP (p, ID::intensity, 9.f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setVisible (true);
    for (int k = 0; k < 40; ++k) { run (p, noiseBass (96000, 4800, 2, (unsigned) k), 512); juce::MessageManager::getInstance()->runDispatchLoopUntil (30); }
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), "panel.png");
    setP (p, ID::profile, 1.f);                                   // v0.3: WARM
    for (int k = 0; k < 20; ++k) { run (p, noiseBass (96000, 4800, 2, (unsigned) k), 512); juce::MessageManager::getInstance()->runDispatchLoopUntil (30); }
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), "panel_warm.png");
    setP (p, ID::profile, 0.f);
    const std::pair<int, const char*> modes[] = { { 3, "panel_gr.png" }, { 4, "panel_gon.png" }, { 5, "panel_osc.png" }, { 2, "panel_lufs.png" } };
    for (auto [m, name] : modes)
    {
        setP (p, p.ids().meterMode, (float) m);
        for (int k = 0; k < 30; ++k) { run (p, noiseBass (96000, 4800, 2, (unsigned) (100 + k)), 512); juce::MessageManager::getInstance()->runDispatchLoopUntil (30); }
        writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), name);
    }
    setP (p, p.ids().meterMode, 0.f);
    auto* cp = core396::CreditsPanel::show (*ed, p, core396::PowerLogo::Style::core(), core396::CreditsPanel::diagram);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), "panel_diagram.png");
    std::printf ("%s\n", cp->text (core396::CreditsPanel::diagram).toRawUTF8());
    cp->close();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    auto* cp2 = core396::CreditsPanel::show (*ed, p, core396::PowerLogo::Style::core(), core396::CreditsPanel::credits);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), "panel_credits.png");
    std::printf ("%s\n", cp2->text (core396::CreditsPanel::credits).toRawUTF8());
    cp2->close();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String mode = argc > 1 ? argv[1] : "checks";
    if (mode == "sound" && argc > 4) testSound (juce::File (argv[2]), juce::File (argv[3]), argv[4]);
    else if (mode == "render") { render(); return 0; }
    else testChecks();
    std::printf ("\n%d passed, %d failed\n", passes, fails);
    return fails == 0 ? 0 : 1;
}
