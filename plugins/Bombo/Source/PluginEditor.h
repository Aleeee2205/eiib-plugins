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
    void timerCallback() override { repaint (curveArea.expanded (8)); }

    BomboProcessor& processor;
    eiib::LookAndFeel lnf { { juce::Colour (0xffffc93c), juce::Colour (0xffff5a36), juce::Colour (0xff4fc3f7) } };

    eiib::Knob depth;
    eiib::Choice shape, rate;
    juce::Rectangle<int> curveArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BomboEditor)
};
