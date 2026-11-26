#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "VaivenDsp.h"

class VaivenProcessor : public juce::AudioProcessor
{
public:
    VaivenProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> displayPhase { 0.0f };
    std::atomic<float> displayPan { 0.0f };

private:
    vaiven::Engine engine;
    double freeRunPpq = 0.0;

    std::atomic<float>* rateParam   = nullptr;
    std::atomic<float>* shapeParam  = nullptr;
    std::atomic<float>* depthParam  = nullptr;
    std::atomic<float>* offsetParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VaivenProcessor)
};
