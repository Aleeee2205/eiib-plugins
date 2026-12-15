#include "PluginEditor.h"

namespace pal
{
    const juce::Colour ink    { 0xff1b1530 }; // contorno
    const juce::Colour bg     { 0xffffd447 }; // amarillo
    const juce::Colour panel  { 0xfffff4d6 };
    const juce::Colour orange { 0xffff6b3d };
    const juce::Colour teal   { 0xff2ec4b6 };
    const juce::Colour pink   { 0xffff5d8f };
    const juce::Colour shadow { 0x401b1530 };
}

static constexpr float kOutline = 4.0f;

static void cartoonBox (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill, float radius)
{
    g.setColour (pal::ink);
    g.fillRoundedRectangle (r.translated (5.0f, 5.0f), radius);     // sombra dura
    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (pal::ink);
    g.drawRoundedRectangle (r, radius, kOutline);
}

//==============================================================================
CartoonLook::CartoonLook()
{
    setColour (juce::Label::textColourId, pal::ink);
    setColour (juce::Slider::textBoxTextColourId, pal::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
}

void CartoonLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (10.0f);
    const float size = juce::jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float rad = size * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    const auto fill = s.getProperties().getWithDefault ("col", (int) pal::orange.getARGB());

    // pista
    juce::Path track;
    track.addCentredArc (c.x, c.y, rad - 4.0f, rad - 4.0f, 0.0f, a0, a1, true);
    g.setColour (pal::ink.withAlpha (0.18f));
    g.strokePath (track, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // valor (para Curve se dibuja desde el centro)
    const bool bipolar = s.getMinimum() < 0.0;
    const float from = bipolar ? (a0 + a1) * 0.5f : a0;
    juce::Path val;
    val.addCentredArc (c.x, c.y, rad - 4.0f, rad - 4.0f, 0.0f, from, ang, true);
    g.setColour (juce::Colour ((juce::uint32) (int) fill));
    g.strokePath (val, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // perilla
    auto knob = r.reduced (16.0f);
    g.setColour (pal::ink);
    g.fillEllipse (knob.translated (4.0f, 4.0f));
    g.setColour (pal::panel);
    g.fillEllipse (knob);
    g.setColour (pal::ink);
    g.drawEllipse (knob, kOutline);

    // indicador
    const float kr = knob.getWidth() * 0.5f;
    juce::Line<float> ln (c.getPointOnCircumference (kr * 0.25f, ang), c.getPointOnCircumference (kr * 0.78f, ang));
    g.drawLine (ln, 6.0f);

    // carita: dos ojitos
    g.fillEllipse (juce::Rectangle<float> (5.0f, 7.0f).withCentre (c.translated (-kr * 0.28f, kr * 0.35f)));
    g.fillEllipse (juce::Rectangle<float> (5.0f, 7.0f).withCentre (c.translated ( kr * 0.28f, kr * 0.35f)));
}

//==============================================================================
void CassetteView::advance (float dt)
{
    angle += dt * speed * juce::MathConstants<float>::twoPi * 0.9f;
    angle = std::fmod (angle, juce::MathConstants<float>::twoPi);
    repaint();
}

void CassetteView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (8.0f);
    b.removeFromRight (5.0f); b.removeFromBottom (5.0f);
    cartoonBox (g, b, pal::orange, 22.0f);

    // etiqueta
    auto label = b.reduced (b.getWidth() * 0.07f, b.getHeight() * 0.1f).removeFromTop (b.getHeight() * 0.52f);
    g.setColour (pal::panel);
    g.fillRoundedRectangle (label, 12.0f);
    g.setColour (pal::ink);
    g.drawRoundedRectangle (label, 12.0f, 3.0f);

    // ventana con los carretes
    auto win = label.reduced (label.getWidth() * 0.16f, label.getHeight() * 0.2f);
    g.setColour (pal::ink);
    g.fillRoundedRectangle (win, win.getHeight() * 0.5f);

    const float rr = win.getHeight() * 0.42f;
    for (int i = 0; i < 2; ++i)
    {
        const auto c = juce::Point<float> (i == 0 ? win.getX() + win.getHeight() * 0.5f
                                                  : win.getRight() - win.getHeight() * 0.5f,
                                           win.getCentreY());
        g.setColour (pal::panel);
        g.fillEllipse (juce::Rectangle<float> (rr * 2, rr * 2).withCentre (c));
        g.setColour (pal::ink);
        for (int k = 0; k < 6; ++k) // dientes
        {
            const float a = angle + (float) k * juce::MathConstants<float>::twoPi / 6.0f;
            g.drawLine (juce::Line<float> (c.getPointOnCircumference (rr * 0.25f, a),
                                           c.getPointOnCircumference (rr * 0.8f, a)), 3.5f);
        }
        g.fillEllipse (juce::Rectangle<float> (rr * 0.5f, rr * 0.5f).withCentre (c));
    }

    // cinta entre carretes
    g.setColour (juce::Colour (0xff6b3b2a));
    g.fillRect (win.reduced (win.getHeight() * 0.9f, 0).withHeight (6.0f).withY (win.getBottom() - 12.0f));

    // texto
    g.setColour (pal::ink);
    g.setFont (juce::FontOptions (b.getHeight() * 0.11f, juce::Font::bold));
    g.drawText ("FRENAZO", label.removeFromTop (label.getHeight() * 0.22f).translated (0, 4.0f),
                juce::Justification::centred);

    // velocidad abajo
    auto foot = b.removeFromBottom (b.getHeight() * 0.3f).reduced (b.getWidth() * 0.2f, 10.0f);
    g.setColour (pal::ink.withAlpha (0.25f));
    g.fillRoundedRectangle (foot, foot.getHeight() * 0.5f);
    g.setColour (pal::bg);
    g.fillRoundedRectangle (foot.withWidth (juce::jmax (foot.getHeight(), foot.getWidth() * speed)), foot.getHeight() * 0.5f);
    g.setColour (pal::ink);
    g.drawRoundedRectangle (foot, foot.getHeight() * 0.5f, 3.0f);
    g.setFont (juce::FontOptions (foot.getHeight() * 0.6f, juce::Font::bold));
    g.drawText (juce::String ((int) std::round (speed * 100.0f)) + "%", foot, juce::Justification::centred);
}

//==============================================================================
void PlayButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (6.0f);
    b.removeFromRight (5.0f); b.removeFromBottom (5.0f);
    if (down) b.translate (3.0f, 3.0f);

    const bool on = getToggleState();
    cartoonBox (g, b, on ? pal::teal : pal::pink, b.getHeight() * 0.5f);
    if (over) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (b, b.getHeight() * 0.5f); }

    auto icon = b.withSizeKeepingCentre (b.getHeight() * 0.38f, b.getHeight() * 0.38f).translated (-b.getWidth() * 0.22f, 0);
    g.setColour (pal::ink);
    if (on)
    {   // ícono pausa = está sonando, toca para frenar
        g.fillRoundedRectangle (icon.removeFromLeft (icon.getWidth() * 0.36f), 3.0f);
        g.fillRoundedRectangle (icon.removeFromRight (icon.getWidth() * 0.56f), 3.0f);
    }
    else
    {
        juce::Path tri;
        tri.addTriangle (icon.getX(), icon.getY(), icon.getX(), icon.getBottom(), icon.getRight(), icon.getCentreY());
        g.fillPath (tri);
    }

    g.setFont (juce::FontOptions (b.getHeight() * 0.36f, juce::Font::bold));
    g.drawText (on ? "PLAY" : "STOP", b.withTrimmedLeft (b.getWidth() * 0.4f), juce::Justification::centredLeft);
}

//==============================================================================
FrenazoEditor::FrenazoEditor (FrenazoProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);

    addAndMakeVisible (cassette);
    addAndMakeVisible (playButton);
    playAtt = std::make_unique<BA> (proc.apvts, "play", playButton);

    setupKnob (stopKnob,  stopLabel,  "STOP TIME");
    setupKnob (startKnob, startLabel, "START TIME");
    setupKnob (curveKnob, curveLabel, "CURVE");
    stopKnob.getProperties().set  ("col", (int) pal::pink.getARGB());
    startKnob.getProperties().set ("col", (int) pal::teal.getARGB());
    curveKnob.getProperties().set ("col", (int) pal::orange.getARGB());

    stopAtt  = std::make_unique<SA> (proc.apvts, "stop",  stopKnob);
    startAtt = std::make_unique<SA> (proc.apvts, "start", startKnob);
    curveAtt = std::make_unique<SA> (proc.apvts, "curve", curveKnob);
    curveKnob.setDoubleClickReturnValue (true, 0.0);
    stopKnob.setDoubleClickReturnValue (true, 500.0);
    startKnob.setDoubleClickReturnValue (true, 300.0);

    setResizable (true, true);
    setResizeLimits (420, 330, 1260, 990);
    getConstrainer()->setFixedAspectRatio (560.0 / 440.0);
    setSize (560, 440);
    startTimerHz (60);
}

FrenazoEditor::~FrenazoEditor() { setLookAndFeel (nullptr); }

void FrenazoEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    s.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (s);
    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    addAndMakeVisible (l);
}

void FrenazoEditor::paint (juce::Graphics& g)
{
    g.fillAll (pal::bg);
    // puntitos de fondo
    g.setColour (pal::shadow.withAlpha (0.12f));
    for (int y = 10; y < getHeight(); y += 22)
        for (int x = ((y / 22) % 2) * 11 + 10; x < getWidth(); x += 22)
            g.fillEllipse ((float) x, (float) y, 4.0f, 4.0f);

    auto bottom = getLocalBounds().toFloat().removeFromBottom (getHeight() * 0.44f).reduced (12.0f, 8.0f);
    bottom.removeFromRight (5.0f); bottom.removeFromBottom (5.0f);
    cartoonBox (g, bottom, pal::panel, 20.0f);

    g.setColour (pal::ink);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("EiiB MUSIC", getLocalBounds().removeFromTop (22).reduced (14, 0), juce::Justification::centredRight);
}

void FrenazoEditor::resized()
{
    auto b = getLocalBounds();
    b.removeFromTop (14);
    auto top = b.removeFromTop ((int) (getHeight() * 0.56f) - 14);
    auto btn = top.removeFromRight ((int) (getWidth() * 0.3f)).reduced (6, 0);
    cassette.setBounds (top.reduced (8, 0));
    playButton.setBounds (btn.withSizeKeepingCentre (btn.getWidth(), (int) (getHeight() * 0.18f)));

    auto knobs = b.reduced (22, 18);
    const int w = knobs.getWidth() / 3;
    juce::Slider* ks[] = { &stopKnob, &startKnob, &curveKnob };
    juce::Label*  ls[] = { &stopLabel, &startLabel, &curveLabel };
    for (int i = 0; i < 3; ++i)
    {
        auto col = knobs.removeFromLeft (w);
        ls[i]->setBounds (col.removeFromTop (20));
        ks[i]->setBounds (col);
    }
}

void FrenazoEditor::timerCallback()
{
    cassette.setSpeed (proc.getMotorSpeed());
    cassette.advance (1.0f / 60.0f);
}
