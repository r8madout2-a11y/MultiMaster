#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include "Presets.h"

constexpr int numEq = 8, numComp = 4;

class MultiMasterProcessor : public juce::AudioProcessor
{
public:
    MultiMasterProcessor();
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static std::array<float, 6> design (double sr, int type, float f, float q, float gainDb);

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MultiMaster"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return numPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    void applyPreset (int);
    float get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPeak {0}, outPeak {0}, truePeak {0}, lufsS {-70}, lufsI {-70}, corr {0}, limGr {0};
    std::array<std::atomic<float>, numComp> compGr {};
    std::array<std::atomic<float>, 2048> scope {}, scopeSide {};
    juce::ValueTree abState;   // segundo estado para comparar A/B
    std::atomic<int> scopePos {0};
    std::atomic<bool> resetMeters {false};

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    using LR = juce::dsp::LinkwitzRileyFilter<float>;
    struct EqP { std::atomic<float> *on, *type, *f, *g, *q; } eqp[numEq];
    struct CompP { std::atomic<float> *thr, *ratio, *att, *rel, *knee, *makeup, *byp, *solo, *mute; } cp[numComp];

    void updateEq();
    void process (juce::dsp::AudioBlock<float>);

    std::array<Filter, numEq> eq;
    LR x1, x2, x3, apLow, apHigh;
    std::array<BandComp, numComp> comp;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };
    juce::dsp::Oversampling<float> tpOs { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };
    Limiter limiter;
    Loudness loudness;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 16384 };
    juce::AudioBuffer<float> dry, tpBuf;
    juce::dsp::IIR::Filter<float> sideHp, excHp[2];
    juce::SmoothedValue<float> inG, outG, widthS, excS, bypS, thrS;
    float dryPow = 0, wetPow = 0, matchG = 1;
    double sr = 44100;
    int maxBlock = 512, program = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultiMasterProcessor)
};
