#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TapeStopDSP.h"

class FrenazoProcessor : public juce::AudioProcessor
{
public:
    FrenazoProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Frenazo"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float getMotorSpeed() const { return dsp.getSpeed(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static constexpr double maxTimeMs = 10000.0;

private:
    TapeStopDSP dsp;
    std::atomic<float>* play = nullptr;
    std::atomic<float>* stopTime = nullptr;
    std::atomic<float>* startTime = nullptr;
    std::atomic<float>* curve = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrenazoProcessor)
};
