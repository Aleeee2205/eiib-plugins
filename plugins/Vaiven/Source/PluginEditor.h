#pragma once

#include "PluginProcessor.h"
#include "EiiBUI.h"

class VaivenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VaivenEditor (VaivenProcessor&);
    ~VaivenEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint (displayArea.expanded (8)); }

    VaivenProcessor& processor;
    eiib::LookAndFeel lnf { { juce::Colour (0xff7ce0c3), juce::Colour (0xff2b7cff), juce::Colour (0xffff8a3d) } };

    eiib::Choice rate, shape;
    eiib::Knob depth, offset;
    juce::Rectangle<int> displayArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VaivenEditor)
};
