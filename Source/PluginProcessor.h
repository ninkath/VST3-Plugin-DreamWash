#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "dsp/Tvilling.h"
#include "dsp/Nordlys.h"
#include "dsp/Ekko.h"
#include "dsp/Natt.h"

class DreamWashProcessor : public juce::AudioProcessor
{
public:
    DreamWashProcessor();
    ~DreamWashProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }

    const juce::String getName() const override             { return "DreamWash"; }
    bool acceptsMidi() const override                       { return false; }
    bool producesMidi() const override                      { return false; }
    bool isMidiEffect() const override                      { return false; }
    double getTailLengthSeconds() const override            { return 30.0; }

    int getNumPrograms() override                           { return 1; }
    int getCurrentProgram() override                        { return 0; }
    void setCurrentProgram (int) override                   {}
    const juce::String getProgramName (int) override        { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** 0 = full dream pop wash, 1 = chorus and short delay rhythm sound, 2 = shimmer pad. */
    void applyPreset (int index);

    juce::AudioProcessorValueTreeState apvts;

    /** Remembered editor width, saved with the project. */
    int editorWidth = 1240;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* raw (const char* id) const;

    dw::Tvilling tvilling;
    dw::Nordlys  nordlys;
    dw::Ekko     ekko;
    dw::Natt     natt;

    struct
    {
        std::atomic<float> *on, *depth, *rate, *regen, *mix, *sec, *prim, *secMode;
    } tv {};

    struct
    {
        std::atomic<float> *on, *dTime, *dReps, *dSens, *dMix, *dMode, *subdiv,
                           *rDecay, *rDamp, *rSens, *rMix, *rMode, *order;
    } nl {};

    struct
    {
        std::atomic<float> *on, *time, *fdbk, *blend, *rate, *depth, *tone, *mode;
    } ek {};

    struct
    {
        std::atomic<float> *on, *decay, *mod, *mix, *lo, *hi, *pitch, *algo, *swell;
    } nt {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DreamWashProcessor)
};
