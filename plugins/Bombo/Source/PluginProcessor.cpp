#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "EiiBUI.h"

BomboProcessor::BomboProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      state (*this, nullptr, "BOMBO", createLayout())
{
    depthParam = state.getRawParameterValue ("depth");
    shapeParam = state.getRawParameterValue ("shape");
    rateParam  = state.getRawParameterValue ("rate");
    modeParam  = state.getRawParameterValue ("mode");
    threshParam = state.getRawParameterValue ("threshold");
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

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 2 }, "Modo",
        bombo::modeNames, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "threshold", 2 }, "Umbral",
        NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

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
    if (out != layouts.getMainInputChannelSet())
        return false;

    // sidechain: apagado, mono o estéreo
    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void BomboProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto mainIn  = getBusBuffer (buffer, true, 0);
    auto mainOut = getBusBuffer (buffer, false, 0);
    for (int ch = mainIn.getNumChannels(); ch < mainOut.getNumChannels(); ++ch)
        mainOut.clear (ch, 0, mainOut.getNumSamples());

    // entrada de sidechain (si el DAW la conectó)
    const float* scL = nullptr;
    const float* scR = nullptr;
    if (getBusCount (true) > 1)
        if (auto* scBus = getBus (true, 1); scBus != nullptr && scBus->isEnabled())
        {
            auto sc = getBusBuffer (buffer, true, 1);
            if (sc.getNumChannels() > 0) scL = sc.getReadPointer (0);
            if (sc.getNumChannels() > 1) scR = sc.getReadPointer (1);
        }

    auto time = eiib::readHostTime (getPlayHead(), freeRunPpq);

    engine.setParameters (depthParam->load() / 100.0f,
                          (int) shapeParam->load(),
                          (int) rateParam->load(),
                          (int) modeParam->load(),
                          threshParam->load());

    freeRunPpq = engine.process (mainOut, time.ppq, time.bpm, scL, scR);

    if (engine.consumeTrigger())
        triggerCount.fetch_add (1);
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
