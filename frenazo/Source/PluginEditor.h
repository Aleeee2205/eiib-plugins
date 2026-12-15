#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Look & feel cartoon: contornos gruesos, colores planos, sombras duras
class CartoonLook : public juce::LookAndFeel_V4
{
public:
    CartoonLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

// Casete animado: los carretes giran a la velocidad del motor
class CassetteView : public juce::Component
{
public:
    void setSpeed (float s) { speed = s; }
    void advance (float dt);
    void paint (juce::Graphics&) override;
private:
    float speed = 1.0f, angle = 0.0f;
};

class PlayButton : public juce::Button
{
public:
    PlayButton() : juce::Button ("Play") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class FrenazoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FrenazoEditor (FrenazoProcessor&);
    ~FrenazoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name);

    FrenazoProcessor& proc;
    CartoonLook look;
    CassetteView cassette;
    PlayButton playButton;
    juce::Slider stopKnob, startKnob, curveKnob;
    juce::Label stopLabel, startLabel, curveLabel;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> stopAtt, startAtt, curveAtt;
    std::unique_ptr<BA> playAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FrenazoEditor)
};
