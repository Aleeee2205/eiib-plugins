#include "PluginEditor.h"

BomboEditor::BomboEditor (BomboProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      depth     (p.state, "depth",     "MIX"),
      threshold (p.state, "threshold", "UMBRAL"),
      shape     (p.state, "shape",     "CURVA"),
      rate      (p.state, "rate",      "RITMO"),
      mode      (p.state, "mode",      "MODO")
{
    setLookAndFeel (&lnf);
    for (auto* c : std::initializer_list<juce::Component*> { &depth, &threshold, &shape, &rate, &mode })
        addAndMakeVisible (c);

    shape.box.onChange = [this] { repaint (curveArea.expanded (8)); };
    depth.slider.onValueChange = [this] { depth.repaint(); repaint (curveArea.expanded (8)); };
    mode.box.onChange  = [this] { updateModeUI(); };

    lastTriggerCount = processor.triggerCount.load();
    updateModeUI();

    setSize (600, 540);
    startTimerHz (30);
}

BomboEditor::~BomboEditor()
{
    setLookAndFeel (nullptr);
}

void BomboEditor::updateModeUI()
{
    const bool sc = mode.box.getSelectedItemIndex() == 1;
    threshold.setEnabled (sc);
    threshold.setAlpha (sc ? 1.0f : 0.4f);
    // en sidechain el "ritmo" es cuánto dura la bajada después de cada golpe
    rate.label.setText (sc ? "LARGO" : "RITMO", juce::dontSendNotification);
    repaint();
}

void BomboEditor::timerCallback()
{
    const int count = processor.triggerCount.load();
    if (count != lastTriggerCount)
    {
        lastTriggerCount = count;
        ledFrames = 4;
        repaint (ledArea.expanded (6));
    }
    else if (ledFrames > 0 && --ledFrames == 0)
    {
        repaint (ledArea.expanded (6));
    }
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

    g.setColour (eiib::colours::ink);
    g.strokePath (curve, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (theme.accent);
    g.strokePath (curve, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // lucecita del sidechain: se prende con cada golpe que entra
    const bool sc = mode.box.getSelectedItemIndex() == 1;
    auto led = ledArea.toFloat();
    eiib::cartoonBox (g, led, sc ? eiib::colours::white : juce::Colour (0xffefe3c6), 14.0f, 3.0f);
    auto dot = juce::Rectangle<float> (22.0f, 22.0f).withCentre ({ led.getX() + 24.0f, led.getCentreY() });
    g.setColour (ledFrames > 0 ? theme.accent2 : eiib::colours::paper.darker (0.15f));
    g.fillEllipse (dot);
    g.setColour (eiib::colours::ink);
    g.drawEllipse (dot, 3.0f);
    g.setFont (eiib::titleFont (18.0f));
    g.setColour (eiib::colours::ink.withAlpha (sc ? 1.0f : 0.4f));
    g.drawText ("GOLPE", led.withTrimmedLeft (40.0f).translated (0.0f, 2.0f), juce::Justification::centredLeft);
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

    auto bottom = r.removeFromBottom (150);
    curveArea = r.withTrimmedRight (6).withTrimmedBottom (12);

    bottom.removeFromTop (6);
    auto modeCol = bottom.removeFromLeft (190);
    mode.setBounds (modeCol.removeFromTop (68));
    modeCol.removeFromTop (14);
    ledArea = modeCol.removeFromTop (42).withTrimmedRight (40);

    threshold.setBounds (bottom.withTrimmedLeft (20));
}
