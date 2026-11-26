#pragma once

#include "PluginProcessor.h"
#include "EiiBUI.h"

class MutanteEditor : public juce::AudioProcessorEditor
{
public:
    explicit MutanteEditor (MutanteProcessor&);
    ~MutanteEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MutanteProcessor& processor;
    eiib::LookAndFeel lnf { { juce::Colour (0xffb79cff), juce::Colour (0xffff4fa3), juce::Colour (0xffffe14d) } };

    eiib::Knob pitch, formant, drive, mix, output;
    juce::TextButton robotButton { "ROBOT" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> robotAttachment;
    juce::Rectangle<int> mainPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutanteEditor)
};
