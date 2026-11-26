#pragma once

#include "PluginProcessor.h"
#include "EiiBUI.h"

class BomboEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BomboEditor (BomboProcessor&);
    ~BomboEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateModeUI();

    BomboProcessor& processor;
    eiib::LookAndFeel lnf { { juce::Colour (0xffffc93c), juce::Colour (0xffff5a36), juce::Colour (0xff4fc3f7) } };

    eiib::Knob depth, threshold;
    eiib::Choice shape, rate, mode;
    juce::Rectangle<int> curveArea, ledArea;

    int lastTriggerCount = 0;
    int ledFrames = 0;   // cuántos frames más se queda prendida la luz

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BomboEditor)
};
