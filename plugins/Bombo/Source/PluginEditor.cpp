#include "PluginEditor.h"

BomboEditor::BomboEditor (BomboProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      depth (p.state, "depth", "MIX"),
      shape (p.state, "shape", "CURVA"),
      rate  (p.state, "rate",  "RITMO")
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (depth);
    addAndMakeVisible (shape);
    addAndMakeVisible (rate);

    shape.box.onChange = [this] { repaint(); };

    setSize (580, 440);
    startTimerHz (30);
}

BomboEditor::~BomboEditor()
{
    setLookAndFeel (nullptr);
}

void BomboEditor::paint (juce::Graphics& g)
{
    const auto& theme = lnf.theme;
    eiib::halftoneBackground (g, getLocalBounds(), theme);
    eiib::drawHeader (g, getLocalBounds().removeFromTop (70), "Bombo", theme);

    // Pantalla de la curva
    auto area = curveArea.toFloat();
    eiib::cartoonBox (g, area, eiib::colours::paper, 16.0f);

    auto plot = area.reduced (18.0f);

    // rejilla de 4 partes
    g.setColour (eiib::colours::ink.withAlpha (0.12f));
    for (int i = 1; i < 4; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / 4.0f;
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 2.0f);
    }

    const float depthVal = (float) depth.slider.getValue() / 100.0f;
    const int shapeIdx = shape.box.getSelectedItemIndex();

    juce::Path curve, fill;
    const int steps = (int) plot.getWidth();
    for (int i = 0; i <= steps; ++i)
    {
        const float p = (float) i / (float) steps;
        const float gain = 1.0f - depthVal * bombo::envelope (shapeIdx, p);
        const float x = plot.getX() + p * plot.getWidth();
        const float y = plot.getBottom() - gain * plot.getHeight();
        if (i == 0) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, plot.getBottom()); }
        else        curve.lineTo (x, y);
        fill.lineTo (x, y);
    }
    fill.lineTo (plot.getRight(), plot.getBottom());
    fill.closeSubPath();

    g.setColour (theme.accent.withAlpha (0.25f));
    g.fillPath (fill);

    const juce::PathStrokeType outline (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType inner   (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (eiib::colours::ink);
    g.strokePath (curve, outline);
    g.setColour (theme.accent);
    g.strokePath (curve, inner);

    // cursor: bolita que va montada en la curva
    const float ph = processor.displayPhase.load();
    const float gainNow = 1.0f - depthVal * bombo::envelope (shapeIdx, ph);
    const float cx = plot.getX() + ph * plot.getWidth();
    const float cy = plot.getBottom() - gainNow * plot.getHeight();
    g.setColour (eiib::colours::ink.withAlpha (0.35f));
    g.drawLine (cx, plot.getY(), cx, plot.getBottom(), 2.0f);
    auto ball = juce::Rectangle<float> (18.0f, 18.0f).withCentre ({ cx, cy });
    g.setColour (theme.accent2);
    g.fillEllipse (ball);
    g.setColour (eiib::colours::ink);
    g.drawEllipse (ball, 3.0f);
}

void BomboEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (60);

    auto left = r.removeFromLeft (190);
    depth.setBounds (left.removeFromTop (190));
    left.removeFromTop (6);
    shape.setBounds (left.removeFromTop (68));
    left.removeFromTop (4);
    rate.setBounds (left.removeFromTop (68));

    r.removeFromLeft (20);
    curveArea = r.withTrimmedRight (6).withTrimmedBottom (6);
}
