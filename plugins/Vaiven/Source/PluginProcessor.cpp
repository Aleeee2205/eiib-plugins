#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "EiiBUI.h"

VaivenProcessor::VaivenProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "VAIVEN", createLayout())
{
    rateParam   = state.getRawParameterValue ("rate");
    shapeParam  = state.getRawParameterValue ("shape");
    depthParam  = state.getRawParameterValue ("depth");
    offsetParam = state.getRawParameterValue ("offset");
}

juce::AudioProcessorValueTreeState::ParameterLayout VaivenProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Ritmo",
        vaiven::rateNames, 6));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "shape", 1 }, "Forma",
        vaiven::shapeNames, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Profundidad",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "offset", 1 }, "Fase",
        NormalisableRange<float> (0.0f, 360.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel (String (CharPointer_UTF8 ("\xc2\xb0")))));

    return layout;
}

void VaivenProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

bool VaivenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo())
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void VaivenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // entrada mono -> la copiamos a los dos lados antes de panear
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    auto time = eiib::readHostTime (getPlayHead(), freeRunPpq);

    engine.setParameters ((int) rateParam->load(),
                          (int) shapeParam->load(),
                          depthParam->load() / 100.0f,
                          offsetParam->load());

    freeRunPpq = engine.process (buffer, time.ppq, time.bpm);
    displayPhase.store (engine.getPhase());
    displayPan.store (engine.getPan());
}

juce::AudioProcessorEditor* VaivenProcessor::createEditor()
{
    return new VaivenEditor (*this);
}

void VaivenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VaivenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VaivenProcessor();
}
