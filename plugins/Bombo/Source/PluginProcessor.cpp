#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "EiiBUI.h"

BomboProcessor::BomboProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "BOMBO", createLayout())
{
    depthParam = state.getRawParameterValue ("depth");
    shapeParam = state.getRawParameterValue ("shape");
    rateParam  = state.getRawParameterValue ("rate");
}

juce::AudioProcessorValueTreeState::ParameterLayout BomboProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "shape", 1 }, "Curva",
        bombo::shapeNames, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Ritmo",
        bombo::rateNames, 2));

    return layout;
}

void BomboProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

bool BomboProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void BomboProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    auto time = eiib::readHostTime (getPlayHead(), freeRunPpq);

    engine.setParameters (depthParam->load() / 100.0f,
                          (int) shapeParam->load(),
                          (int) rateParam->load());

    freeRunPpq = engine.process (buffer, time.ppq, time.bpm);
    displayPhase.store (engine.getPhase());
}

juce::AudioProcessorEditor* BomboProcessor::createEditor()
{
    return new BomboEditor (*this);
}

void BomboProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BomboProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BomboProcessor();
}
