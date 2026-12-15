#include "PluginProcessor.h"
#include "PluginEditor.h"

FrenazoProcessor::FrenazoProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    play      = apvts.getRawParameterValue ("play");
    stopTime  = apvts.getRawParameterValue ("stop");
    startTime = apvts.getRawParameterValue ("start");
    curve     = apvts.getRawParameterValue ("curve");
}

juce::AudioProcessorValueTreeState::ParameterLayout FrenazoProcessor::createLayout()
{
    using namespace juce;
    auto msRange = NormalisableRange<float> (1.0f, (float) maxTimeMs, 0.0f, 0.3f); // skew: más resolución abajo

    auto msText = [] (float v, int) {
        return v < 1000.0f ? String ((int) std::round (v)) + " ms"
                           : String (v / 1000.0f, 2) + " s";
    };

    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "play", 1 }, "Play", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "stop", 1 }, "Stop Time", msRange, 500.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (msText)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "start", 1 }, "Start Time", msRange, 300.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (msText)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "curve", 1 }, "Curve",
                    NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) {
                        return String ((int) std::round (v * 100.0f)) + " %"; })));
    return layout;
}

bool FrenazoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void FrenazoProcessor::prepareToPlay (double sampleRate, int)
{
    dsp.setPlaying (play->load() > 0.5f);
    dsp.prepare (sampleRate, getTotalNumOutputChannels(), maxTimeMs / 1000.0);
}

void FrenazoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    dsp.setStopTimeMs  (stopTime->load());
    dsp.setStartTimeMs (startTime->load());
    dsp.setCurve       (curve->load());
    dsp.setPlaying     (play->load() > 0.5f);

    dsp.process (buffer.getArrayOfWritePointers(), buffer.getNumSamples());
}

void FrenazoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void FrenazoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* FrenazoProcessor::createEditor() { return new FrenazoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FrenazoProcessor(); }
