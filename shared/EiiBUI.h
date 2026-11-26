#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"

// Estilo visual "cartoon" de EiiB Music: bordes negros gruesos, sombras duras, colores planos.
namespace eiib
{
namespace colours
{
    const juce::Colour ink   { 0xff1b1b1f };   // negro de los contornos
    const juce::Colour paper { 0xfffff8e8 };   // crema de los paneles
    const juce::Colour white { 0xffffffff };
}

struct Theme
{
    juce::Colour background;  // fondo del plugin
    juce::Colour accent;      // color principal (perillas, curvas)
    juce::Colour accent2;     // color secundario (rellenos, detalles)
};

constexpr float stroke = 3.0f;   // grosor del contorno
constexpr float shadow = 5.0f;   // desplazamiento de la sombra

// ---------- fuentes ----------
inline juce::Typeface::Ptr titleTypeface()
{
    static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::LuckiestGuyRegular_ttf,
                                                              BinaryData::LuckiestGuyRegular_ttfSize);
    return tf;
}

inline juce::Typeface::Ptr bodyTypeface()
{
    static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::FredokaSemiBold_ttf,
                                                              BinaryData::FredokaSemiBold_ttfSize);
    return tf;
}

inline juce::Font titleFont (float h) { return juce::Font (juce::FontOptions().withTypeface (titleTypeface()).withHeight (h)); }
inline juce::Font bodyFont  (float h) { return juce::Font (juce::FontOptions().withTypeface (bodyTypeface()).withHeight (h)); }

// ---------- dibujos básicos ----------

// Caja con sombra dura y contorno negro
inline void cartoonBox (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill,
                        float corner = 12.0f, float shadowOffset = shadow)
{
    if (shadowOffset > 0.0f)
    {
        g.setColour (colours::ink);
        g.fillRoundedRectangle (r.translated (shadowOffset, shadowOffset), corner);
    }
    g.setColour (fill);
    g.fillRoundedRectangle (r, corner);
    g.setColour (colours::ink);
    g.drawRoundedRectangle (r, corner, stroke);
}

// Texto con contorno negro y sombra, como de muñequitos
inline void outlinedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                          const juce::Font& font, juce::Colour fill, juce::Justification just,
                          float outline = 5.0f, float shadowOffset = 4.0f)
{
    juce::GlyphArrangement glyphs;
    glyphs.addFittedText (font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1);
    juce::Path p;
    glyphs.createPath (p);

    juce::PathStrokeType st (outline, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    g.setColour (colours::ink);
    g.fillPath (p, juce::AffineTransform::translation (shadowOffset, shadowOffset));
    g.strokePath (p, st, juce::AffineTransform::translation (shadowOffset, shadowOffset));
    g.strokePath (p, st);
    g.setColour (fill);
    g.fillPath (p);
}

// Fondo de color con puntitos (trama tipo cómic)
inline void halftoneBackground (juce::Graphics& g, juce::Rectangle<int> area, const Theme& theme)
{
    g.fillAll (theme.background);
    g.setColour (theme.background.darker (0.12f));
    const float spacing = 16.0f;
    int row = 0;
    for (float y = 0.0f; y < (float) area.getHeight() + spacing; y += spacing, ++row)
        for (float x = (row % 2) * spacing * 0.5f; x < (float) area.getWidth() + spacing; x += spacing)
            g.fillEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f);
}

// Encabezado: título grande con contorno + calcomanía "EiiB MUSIC"
inline void drawHeader (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& name, const Theme& theme)
{
    auto a = area.toFloat().reduced (18.0f, 6.0f);
    outlinedText (g, name.toUpperCase(), a.withTrimmedRight (140.0f), titleFont (40.0f),
                  colours::white, juce::Justification::centredLeft, 6.0f, 4.0f);

    // calcomanía inclinada
    auto badge = juce::Rectangle<float> (0.0f, 0.0f, 112.0f, 30.0f)
                    .withCentre ({ a.getRight() - 60.0f, a.getCentreY() + 2.0f });
    juce::Graphics::ScopedSaveState s (g);
    g.addTransform (juce::AffineTransform::rotation (-0.08f, badge.getCentreX(), badge.getCentreY()));
    cartoonBox (g, badge, theme.accent2, 15.0f, 3.0f);
    g.setColour (colours::ink);
    g.setFont (bodyFont (18.0f));
    g.drawText ("EiiB Music", badge, juce::Justification::centred);
}

// ---------- LookAndFeel ----------
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (Theme t) : theme (t), accent (t.accent)
    {
        setColour (juce::Label::textColourId, colours::ink);
        setColour (juce::ComboBox::textColourId, colours::ink);
        setColour (juce::PopupMenu::backgroundColourId, colours::paper);
        setColour (juce::PopupMenu::textColourId, colours::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme.accent);
        setColour (juce::PopupMenu::highlightedTextColourId, colours::white);
        setColour (juce::TextButton::textColourOffId, colours::ink);
        setColour (juce::TextButton::textColourOnId, colours::white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
        auto size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
        auto area   = bounds.withSizeKeepingCentre (size, size);
        auto centre = area.getCentre();
        auto radius = size * 0.5f;
        auto ring   = juce::jmax (6.0f, radius * 0.16f);
        auto angle  = startAngle + pos * (endAngle - startAngle);
        auto arcR   = radius - ring * 0.5f - stroke;

        auto arcPath = [&] (float from, float to)
        {
            juce::Path p;
            p.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, from, to, true);
            return p;
        };

        // aro de fondo: contorno negro + relleno crema
        auto track = arcPath (startAngle, endAngle);
        g.setColour (colours::ink);
        g.strokePath (track, juce::PathStrokeType (ring + stroke * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::paper);
        g.strokePath (track, juce::PathStrokeType (ring, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // valor (bipolar arranca del centro)
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float from = bipolar ? (float) (startAngle + slider.valueToProportionOfLength (0.0) * (endAngle - startAngle))
                                   : startAngle;
        if (std::abs (angle - from) > 0.01f)
        {
            g.setColour (theme.accent);
            g.strokePath (arcPath (juce::jmin (from, angle), juce::jmax (from, angle)),
                          juce::PathStrokeType (ring - 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // cuerpo de la perilla con sombra dura
        auto body = area.reduced (ring + stroke * 3.5f);
        g.setColour (colours::ink);
        g.fillEllipse (body.translated (4.0f, 4.0f));
        g.setColour (theme.accent);
        g.fillEllipse (body);

        // brillo de caricatura
        auto shine = body.reduced (body.getWidth() * 0.18f).withTrimmedBottom (body.getHeight() * 0.35f)
                         .withTrimmedRight (body.getWidth() * 0.3f);
        g.setColour (colours::white.withAlpha (0.35f));
        g.fillEllipse (shine);

        g.setColour (colours::ink);
        g.drawEllipse (body, stroke);

        // indicador: palito gordo con punta blanca
        const float inner = body.getWidth() * 0.5f - 7.0f;
        juce::Point<float> tip  (centre.x + inner * std::sin (angle), centre.y - inner * std::cos (angle));
        juce::Point<float> base (centre.x + inner * 0.25f * std::sin (angle), centre.y - inner * 0.25f * std::cos (angle));
        juce::Path needle;
        needle.startNewSubPath (base);
        needle.lineTo (tip);
        g.setColour (colours::ink);
        g.strokePath (needle, juce::PathStrokeType (juce::jmax (6.0f, radius * 0.11f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::white);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (tip));
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool isDown, int, int, int, int, juce::ComboBox&) override
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (stroke).withTrimmedRight (4.0f).withTrimmedBottom (4.0f);
        if (isDown) r.translate (2.0f, 2.0f);
        cartoonBox (g, r, colours::white, r.getHeight() * 0.5f, isDown ? 2.0f : 4.0f);

        // botoncito redondo con flecha
        auto bubble = juce::Rectangle<float> (r.getHeight() - 8.0f, r.getHeight() - 8.0f)
                         .withCentre ({ r.getRight() - r.getHeight() * 0.5f, r.getCentreY() });
        g.setColour (theme.accent);
        g.fillEllipse (bubble);
        g.setColour (colours::ink);
        g.drawEllipse (bubble, 2.0f);
        juce::Path arrow;
        auto c = bubble.getCentre();
        arrow.addTriangle (c.x - 5.0f, c.y - 2.0f, c.x + 5.0f, c.y - 2.0f, c.x, c.y + 4.0f);
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (16, 1, box.getWidth() - box.getHeight() - 16, box.getHeight() - 6);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override   { return bodyFont (17.0f); }
    juce::Font getPopupMenuFont() override                  { return bodyFont (17.0f); }
    juce::Font getLabelFont (juce::Label& l) override       { return l.getFont(); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (colours::paper);
        g.setColour (colours::ink);
        g.drawRect (0, 0, w, h, (int) stroke);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        const bool on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (stroke).withTrimmedRight (5.0f).withTrimmedBottom (5.0f);
        const float press = (on || down) ? 3.0f : 0.0f;
        r.translate (press, press);
        auto fill = on ? theme.accent2 : colours::white;
        if (highlighted && ! on) fill = fill.darker (0.05f);
        cartoonBox (g, r, fill, 14.0f, 5.0f - press);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down) override
    {
        const bool on = b.getToggleState();
        const float press = (on || down) ? 3.0f : 0.0f;
        auto r = b.getLocalBounds().toFloat().reduced (stroke).withTrimmedRight (5.0f).withTrimmedBottom (5.0f).translated (press, press + 2.0f);
        g.setColour (colours::ink);
        g.setFont (titleFont (22.0f));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
    }

    Theme theme;
    juce::Colour accent;
};

// ---------- componentes ----------

// Etiqueta en letra de título, negra
inline void styleTitleLabel (juce::Label& label, const juce::String& text, juce::Justification just)
{
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (just);
    label.setFont (titleFont (18.0f));
    label.setColour (juce::Label::textColourId, colours::ink);
    label.setInterceptsMouseClicks (false, false);
}

// Perilla con nombre arriba y el valor en una pastillita abajo
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& title)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (slider);

        styleTitleLabel (label, title, juce::Justification::centred);
        addAndMakeVisible (label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
        slider.onValueChange = [this] { repaint(); };
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (22));
        pill = r.removeFromBottom (32).withSizeKeepingCentre (juce::jmin (96, r.getWidth() - 8), 30);
        slider.setBounds (r);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = pill.toFloat().withTrimmedRight (3.0f).withTrimmedBottom (3.0f);
        cartoonBox (g, r, colours::white, r.getHeight() * 0.5f, 3.0f);
        g.setColour (colours::ink);
        g.setFont (bodyFont (16.0f));
        g.drawText (slider.getTextFromValue (slider.getValue()), r, juce::Justification::centred);
    }

    juce::Slider slider;
    juce::Label label;

private:
    juce::Rectangle<int> pill;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Menú desplegable con nombre arriba, conectado a un AudioParameterChoice
class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& title)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramID)))
            box.addItemList (p->choices, 1);
        addAndMakeVisible (box);

        styleTitleLabel (label, title, juce::Justification::centredLeft);
        addAndMakeVisible (label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramID, box);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (22).withTrimmedLeft (6));
        box.setBounds (r.removeFromTop (44));
    }

    juce::ComboBox box;
    juce::Label label;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

// Saca posición de la canción del host. Si el host no da tempo, usa 120.
struct HostTime
{
    double ppq = 0.0;
    double bpm = 120.0;
    bool synced = false;
};

inline HostTime readHostTime (juce::AudioPlayHead* playHead, double& freeRunPpq)
{
    HostTime t;
    t.ppq = freeRunPpq;

    if (playHead != nullptr)
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0)
                    t.bpm = *bpm;

            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition())
                {
                    t.ppq = *ppq;
                    t.synced = true;
                }
        }
    }
    return t;
}
} // namespace eiib
