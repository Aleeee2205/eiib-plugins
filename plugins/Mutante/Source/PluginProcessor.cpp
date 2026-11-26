#include "PluginProcessor.h"
#include "PluginEditor.h"

MutanteProcessor::MutanteProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "MUTANTE", createLayout())
{
    pitchParam   = state.getRawParameterValue ("pitch");
    formantParam = state.getRawParameterValue ("formant");
    robotParam   = state.getRawParameterValue ("robot");
    driveParam   = state.getRawParameterValue ("drive");
    mixParam     = state.getRawParameterValue ("mix");
    outParam     = state.getRawParameterValue ("output");
}

juce::AudioProcessorValueTreeState::ParameterLayout MutanteProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto semis = [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " st"; };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "pitch", 1 }, "Tono",
        NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return (v > 0 ? "+" : "") + String ((int) std::round (v)) + " st"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Formante",
        NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (semis)));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "robot", 1 }, "Robot", false));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Salida",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

void MutanteProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto& s : shifters)  s.prepare (sampleRate);
    for (auto& d : dryDelays) d.prepare (mutante::PitchFormantShifter::latency);
    setLatencySamples (mutante::PitchFormantShifter::latency);

    mixSmooth.reset (sampleRate, 0.05);
    outSmooth.reset (sampleRate, 0.05);
    mixSmooth.setCurrentAndTargetValue (mixParam->load() / 100.0f);
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outParam->load()));
}

bool MutanteProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void MutanteProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const bool robot = robotParam->load() > 0.5f;
    for (auto& s : shifters)
        s.setParameters (pitchParam->load(), formantParam->load(), robot);

    const float driveAmt = driveParam->load() / 100.0f;
    mixSmooth.setTargetValue (mixParam->load() / 100.0f);
    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (outParam->load()));

    for (int i = 0; i < numSamples; ++i)
    {
        const float mix = mixSmooth.getNextValue();
        const float out = outSmooth.getNextValue();

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float in  = data[i];
            const float wet = mutante::drive (shifters[(size_t) ch].processSample (in), driveAmt);
            const float dry = dryDelays[(size_t) ch].process (in);
            data[i] = (dry + mix * (wet - dry)) * out;
        }
    }
}

juce::AudioProcessorEditor* MutanteProcessor::createEditor()
{
    return new MutanteEditor (*this);
}

void MutanteProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MutanteProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MutanteProcessor();
}
