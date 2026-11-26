#include "PluginEditor.h"

VaivenEditor::VaivenEditor (VaivenProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      rate   (p.state, "rate",   "RITMO"),
      shape  (p.state, "shape",  "FORMA"),
      depth  (p.state, "depth",  "PROFUNDIDAD"),
      offset (p.state, "offset", "FASE")
{
    setLookAndFeel (&lnf);
    for (auto* c : std::initializer_list<juce::Component*> { &rate, &shape, &depth, &offset })
        addAndMakeVisible (c);

    setSize (580, 470);
    startTimerHz (30);
}

VaivenEditor::~VaivenEditor()
{
    setLookAndFeel (nullptr);
}

void VaivenEditor::paint (juce::Graphics& g)
{
    const auto& theme = lnf.theme;
    eiib::halftoneBackground (g, getLocalBounds(), theme);
    eiib::drawHeader (g, getLocalBounds().removeFromTop (70), "Vaiven", theme);

    auto area = displayArea.toFloat();
    eiib::cartoonBox (g, area, eiib::colours::paper, 16.0f);

    auto inner = area.reduced (16.0f, 14.0f);
    auto meter = inner.removeFromBottom (24.0f);
    inner.removeFromBottom (10.0f);
    auto plot = inner.withTrimmedLeft (22.0f);

    // L / R
    g.setColour (eiib::colours::ink);
    g.setFont (eiib::titleFont (18.0f));
    g.drawText ("R", juce::Rectangle<float> (area.getX() + 10.0f, plot.getY() - 4.0f, 20.0f, 20.0f), juce::Justification::centred);
    g.drawText ("L", juce::Rectangle<float> (area.getX() + 10.0f, plot.getBottom() - 16.0f, 20.0f, 20.0f), juce::Justification::centred);

    // línea del centro punteada
    g.setColour (eiib::colours::ink.withAlpha (0.25f));
    for (float x = plot.getX(); x < plot.getRight(); x += 14.0f)
        g.fillRoundedRectangle (x, plot.getCentreY() - 1.5f, 7.0f, 3.0f, 1.5f);

    const int shapeIdx = shape.box.getSelectedItemIndex();
    const float depthVal = (float) depth.slider.getValue() / 100.0f;
    const float off = (float) offset.slider.getValue() / 360.0f;
    const float halfH = plot.getHeight() * 0.5f - 8.0f;

    juce::Path wave;
    const int steps = (int) plot.getWidth();
    for (int i = 0; i <= steps; ++i)
    {
        const float p = (float) i / (float) steps;
        const float ph = std::fmod (p + off, 1.0f);
        const float v = depthVal * vaiven::lfo (shapeIdx, ph);
        const float x = plot.getX() + p * plot.getWidth();
        const float y = plot.getCentreY() - v * halfH;
        if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
    }
    g.setColour (eiib::colours::ink);
    g.strokePath (wave, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (theme.accent);
    g.strokePath (wave, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // bolita que sigue el LFO
    float ph = processor.displayPhase.load() - off;
    if (ph < 0.0f) ph += 1.0f;
    const float pan = processor.displayPan.load();
    auto ball = juce::Rectangle<float> (20.0f, 20.0f)
                    .withCentre ({ plot.getX() + ph * plot.getWidth(), plot.getCentreY() - pan * halfH });
    g.setColour (theme.accent2);
    g.fillEllipse (ball);
    g.setColour (eiib::colours::ink);
    g.drawEllipse (ball, 3.0f);

    // medidor L-R en una pastilla
    eiib::cartoonBox (g, meter, eiib::colours::white, meter.getHeight() * 0.5f, 0.0f);
    const float mx = meter.getCentreX() + pan * (meter.getWidth() * 0.5f - 14.0f);
    auto knob = juce::Rectangle<float> (20.0f, 20.0f).withCentre ({ mx, meter.getCentreY() });
    g.setColour (theme.accent);
    g.fillEllipse (knob);
    g.setColour (eiib::colours::ink);
    g.drawEllipse (knob, 3.0f);
}

void VaivenEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (60);

    displayArea = r.removeFromTop (180).withTrimmedRight (6);
    r.removeFromTop (16);

    auto left = r.removeFromLeft (r.getWidth() / 2);
    left.removeFromTop (4);
    rate.setBounds (left.removeFromTop (68).reduced (6, 0));
    left.removeFromTop (6);
    shape.setBounds (left.removeFromTop (68).reduced (6, 0));

    auto w = r.getWidth() / 2;
    depth.setBounds (r.removeFromLeft (w));
    offset.setBounds (r);
}
