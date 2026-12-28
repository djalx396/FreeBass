// FreeBass on 396 Core: the R Bass model (FreeBassEngine.h) as the Core's one module.
#pragma once
#include <core396/core396.h>
#include "FreeBassEngine.h"

namespace ID
{
    // the same IDs as v0.1, so v0.1 sessions open with their settings
    static const juce::String freq { "freq" }, intensity { "intensity" }, gain { "gain" }, orig { "orig" };
    static const juce::String profile { "profile" };            // v0.3: harmonic profile (Renaissance, Warm, Hot)
}

class FreeBassProcessor;

// the Core's engine: one per oversampling factor, each prepared for its own rate
class FreeBassCoreEngine : public core396::Engine
{
public:
    explicit FreeBassCoreEngine (FreeBassProcessor& p) : proc (p) {}
    void prepare (double baseRate, int factor, int maxBlock, int numChannels) override;
    void reset() override { engine.reset(); }
    void update() override;
    void process (double* const* ch, int numCh, int n, core396::StageFilters& f) override;

private:
    FreeBassProcessor& proc;
    freebass::Engine engine;
    freebass::Settings settings;
};

class FreeBassProcessor : public core396::CoreProcessor
{
public:
    FreeBassProcessor();
    std::unique_ptr<core396::Engine> createEngine() override { return std::make_unique<FreeBassCoreEngine> (*this); }
    juce::AudioProcessorEditor* createEditor() override;

    static core396::Config makeConfig();
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float>* freqParam = nullptr;
    std::atomic<float>* intensityParam = nullptr;
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* origParam = nullptr;
    std::atomic<float>* profileParam = nullptr;
    freebass::Telemetry telemetry;            // HARMONICS meter and the CLIP light

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FreeBassProcessor)
};
