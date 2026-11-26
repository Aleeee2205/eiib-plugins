#include "PluginEditor.h"

MutanteEditor::MutanteEditor (MutanteProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      pitch   (p.state, "pitch",   "TONO"),
      formant (p.state, "formant", "FORMANTE"),
      drive   (p.state, "drive",   "DRIVE"),
      mix     (p.state, "mix",     "MIX"),
      output  (p.state, "output",  "SALIDA")
{
    setLookAndFeel (&lnf);

    for (auto* k : { &pitch, &formant, &drive, &mix, &output })
        addAndMakeVisible (*k);

    robotButton.setClickingTogglesState (true);
    addAndMakeVisible (robotButton);
    robotAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, "robot", robotButton);

    // doble clic vuelve a 0
    pitch.slider.setDoubleClickReturnValue (true, 0.0);
    formant.slider.setDoubleClickReturnValue (true, 0.0);

    setSize (580, 500);
}

MutanteEditor::~MutanteEditor()
{
    setLookAndFeel (nullptr);
}

void MutanteEditor::paint (juce::Graphics& g)
{
    const auto& theme = lnf.theme;
    eiib::halftoneBackground (g, getLocalBounds(), theme);
    eiib::drawHeader (g, getLocalBounds().removeFromTop (70), "Mutante", theme);

    eiib::cartoonBox (g, mainPanel.toFloat(), eiib::colours::paper, 20.0f);

    // "+" de adorno entre TONO y FORMANTE
    auto c = mainPanel.toFloat().getCentre();
    g.setColour (eiib::colours::ink);
    g.setFont (eiib::titleFont (34.0f));
    g.drawText ("+", juce::Rectangle<float> (40.0f, 40.0f).withCentre (c.translated (0.0f, -10.0f)), juce::Justification::centred);
}

void MutanteEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (60);

    mainPanel = r.removeFromTop (230).withTrimmedRight (6);
    auto inner = mainPanel.reduced (16, 12);
    auto w = inner.getWidth() / 2;
    pitch.setBounds (inner.removeFromLeft (w).reduced (18, 0));
    formant.setBounds (inner.reduced (18, 0));

    r.removeFromTop (16);
    auto cell = r.getWidth() / 4;
    auto robotArea = r.removeFromLeft (cell);
    robotButton.setBounds (robotArea.withSizeKeepingCentre (110, 56).translated (0, 6));
    drive.setBounds (r.removeFromLeft (cell));
    mix.setBounds (r.removeFromLeft (cell));
    output.setBounds (r);
}
