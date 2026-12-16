#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

// Interfaz "galaxia + astrologia" compartida por todos los plugins.
namespace galaxy
{
//==============================================================================
struct Theme
{
    juce::Colour main, light, deep1, deep2;
    juce::String title, subtitle;
};

inline juce::Font makeFont (float size, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (size, style));
}

inline juce::Font symbolFont (float size)
{
    return juce::Font (juce::FontOptions ("Segoe UI Symbol", size, juce::Font::plain));
}

//==============================================================================
// Ayudas para crear parametros
inline std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id, const juce::String& name,
                                                            float lo, float hi, float def,
                                                            const juce::String& unit = {},
                                                            int decimals = 0, float skew = 1.0f)
{
    juce::NormalisableRange<float> range (lo, hi);
    range.skew = skew;

    auto attrs = juce::AudioParameterFloatAttributes()
                     .withStringFromValueFunction ([unit, decimals] (float v, int)
                                                   { return juce::String (v, decimals) + unit; });

    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
}

inline std::unique_ptr<juce::AudioParameterChoice> makeChoice (const juce::String& id, const juce::String& name,
                                                              const juce::StringArray& choices, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, def);
}

inline std::unique_ptr<juce::AudioParameterInt> makeInt (const juce::String& id, const juce::String& name,
                                                        int lo, int hi, int def)
{
    return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def);
}

inline std::unique_ptr<juce::AudioParameterBool> makeBool (const juce::String& id, const juce::String& name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

//==============================================================================
// Dibujo
inline void drawSparkle (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col)
{
    juce::Path p;
    p.startNewSubPath (c.x, c.y - r);
    p.quadraticTo (c.x, c.y, c.x + r, c.y);
    p.quadraticTo (c.x, c.y, c.x, c.y + r);
    p.quadraticTo (c.x, c.y, c.x - r, c.y);
    p.quadraticTo (c.x, c.y, c.x, c.y - r);
    p.closeSubPath();
    g.setColour (col);
    g.fillPath (p);
}

inline void drawZodiacWheel (juce::Graphics& g, juce::Point<float> c, float R, const Theme& theme)
{
    const float pi = juce::MathConstants<float>::pi;

    g.setColour (theme.light.withAlpha (0.20f));
    g.drawEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f, 1.5f);
    g.drawEllipse (c.x - R * 0.84f, c.y - R * 0.84f, R * 1.68f, R * 1.68f, 1.0f);
    g.setColour (theme.light.withAlpha (0.14f));
    g.drawEllipse (c.x - R * 0.45f, c.y - R * 0.45f, R * 0.9f, R * 0.9f, 1.0f);

    for (int k = 0; k < 12; ++k)
    {
        const float a = (float) k * pi / 6.0f;
        const float sx = std::sin (a), cy = -std::cos (a);
        g.setColour (theme.light.withAlpha (0.20f));
        g.drawLine (c.x + sx * R * 0.84f, c.y + cy * R * 0.84f, c.x + sx * R, c.y + cy * R, 1.0f);
        g.setColour (theme.light.withAlpha (0.08f));
        g.drawLine (c.x + sx * R * 0.45f, c.y + cy * R * 0.45f, c.x + sx * R * 0.84f, c.y + cy * R * 0.84f, 0.8f);
    }

    juce::Path star;
    for (int t = 0; t < 2; ++t)
    {
        const float off = (float) t * pi;
        star.addTriangle (c.x + std::sin (off) * R * 0.45f,            c.y - std::cos (off) * R * 0.45f,
                          c.x + std::sin (off + 2.0944f) * R * 0.45f,  c.y - std::cos (off + 2.0944f) * R * 0.45f,
                          c.x + std::sin (off + 4.1888f) * R * 0.45f,  c.y - std::cos (off + 4.1888f) * R * 0.45f);
    }
    g.setColour (theme.light.withAlpha (0.16f));
    g.strokePath (star, juce::PathStrokeType (1.0f));

    g.setFont (symbolFont (20.0f));
    g.setColour (theme.light.withAlpha (0.50f));
    for (int k = 0; k < 12; ++k)
    {
        const float a = ((float) k + 0.5f) * pi / 6.0f;
        const float gx = c.x + std::sin (a) * R * 0.92f;
        const float gy = c.y - std::cos (a) * R * 0.92f;
        const auto glyph = juce::String::charToString (static_cast<juce::juce_wchar> (0x2648 + k));
        g.drawText (glyph, juce::Rectangle<float> (28.0f, 28.0f).withCentre ({ gx, gy }), juce::Justification::centred, false);
    }
}

// Panel de "cristal" con borde luminoso
inline void drawGlassPanel (juce::Graphics& g, juce::Rectangle<float> r, const Theme& theme, float corner = 14.0f)
{
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.11f), r.getX(), r.getY(),
                                             juce::Colours::black.withAlpha (0.40f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    g.setGradientFill (juce::ColourGradient (theme.light.withAlpha (0.85f), r.getX(), r.getY(),
                                             theme.main.withAlpha (0.25f), r.getRight(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.5f);

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (r.getX() + corner, r.getY() + 2.0f, r.getRight() - corner, r.getY() + 2.0f, 1.0f);
}

// Fondo de galaxia: degradado, nebulosas, auroras, rueda zodiacal, estrellas, constelaciones y vinieta.
inline void drawBackdrop (juce::Graphics& g, float w, float h, const Theme& theme, bool wheel,
                          int seed = 20260101, int numStars = 170)
{
    if (numStars < 130)
        numStars = 130;

    g.setGradientFill (juce::ColourGradient (theme.deep1, 0.0f, 0.0f, theme.deep2, 0.0f, h, false));
    g.fillAll();

    const float big = juce::jmax (w, h);
    auto cloud = [&g] (float cx, float cy, float r, juce::Colour c, float a)
    {
        g.setGradientFill (juce::ColourGradient (c.withAlpha (a), cx, cy, c.withAlpha (0.0f), cx + r, cy, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    };
    cloud (w * 0.15f, h * 0.30f, big * 0.45f, theme.main, 0.45f);
    cloud (w * 0.90f, h * 0.75f, big * 0.50f, theme.light, 0.25f);
    cloud (w * 0.55f, h * 0.05f, big * 0.30f, theme.main.brighter (0.3f), 0.25f);
    cloud (w * 0.40f, h * 1.00f, big * 0.40f, theme.main.darker (0.2f), 0.35f);
    cloud (w * 0.05f, h * 0.95f, big * 0.25f, theme.light, 0.18f);

    // auroras (cintas de luz)
    auto ribbon = [&] (float y0, float amp, juce::Colour c, float a, float thick, float k)
    {
        juce::Path p;
        p.startNewSubPath (-20.0f, y0);
        p.cubicTo (w * 0.25f, y0 - amp, w * 0.5f, y0 + amp * (0.5f + k), w * 0.75f, y0 - amp * 0.6f);
        p.cubicTo (w * 0.9f, y0 - amp * 0.9f, w, y0, w + 20.0f, y0 + amp * 0.3f);
        g.setColour (c.withAlpha (a * 0.45f));
        g.strokePath (p, juce::PathStrokeType (thick * 1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (a));
        g.strokePath (p, juce::PathStrokeType (thick * 0.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    ribbon (h * 0.22f, 40.0f, theme.main, 0.10f, 44.0f, 0.3f);
    ribbon (h * 0.55f, 55.0f, theme.light, 0.07f, 52.0f, 0.7f);
    ribbon (h * 0.86f, 35.0f, theme.main.brighter (0.4f), 0.09f, 38.0f, 0.1f);

    if (wheel)
        drawZodiacWheel (g, { w * 0.5f, h * 0.60f }, juce::jmin (w, h) * 0.52f, theme);

    juce::Random rng (seed);

    // polvo estelar
    for (int i = 0; i < 360; ++i)
    {
        const float x = rng.nextFloat() * w;
        const float y = rng.nextFloat() * h;
        g.setColour (juce::Colours::white.withAlpha (0.08f + rng.nextFloat() * 0.25f));
        g.fillRect (x, y, 1.0f, 1.0f);
    }

    std::vector<juce::Point<float>> pts;
    for (int i = 0; i < numStars; ++i)
    {
        const float x = rng.nextFloat() * w;
        const float y = rng.nextFloat() * h;
        const float s = 0.6f + rng.nextFloat() * 1.4f;
        const float a = 0.25f + rng.nextFloat() * 0.75f;
        pts.push_back ({ x, y });

        if (s > 1.7f)
        {
            g.setGradientFill (juce::ColourGradient (theme.light.withAlpha (0.35f * a), x, y, theme.light.withAlpha (0.0f), x + 9.0f, y, true));
            g.fillEllipse (x - 9.0f, y - 9.0f, 18.0f, 18.0f);
            drawSparkle (g, { x, y }, s * 3.4f, juce::Colours::white.withAlpha (a));
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (a));
            g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        }
    }

    const int starts[] = { 5, 40, 85, 120 };
    g.setColour (theme.light.withAlpha (0.22f));
    for (int start : starts)
        for (int i = start; i < start + 4; ++i)
            g.drawLine (pts[(size_t) i].x, pts[(size_t) i].y, pts[(size_t) i + 1].x, pts[(size_t) i + 1].y, 0.8f);
    g.setColour (theme.light.withAlpha (0.7f));
    for (int start : starts)
        for (int i = start; i < start + 5; ++i)
            g.fillEllipse (pts[(size_t) i].x - 1.6f, pts[(size_t) i].y - 1.6f, 3.2f, 3.2f);

    // vinieta
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), w * 0.5f, h * 0.5f,
                                             juce::Colours::black.withAlpha (0.55f), w * 0.5f + big * 0.75f, h * 0.5f, true));
    g.fillRect (0.0f, 0.0f, w, h);
}

inline void drawPlanet (juce::Graphics& g, float px, float py, float r, const Theme& theme)
{
    g.setGradientFill (juce::ColourGradient (theme.light, px - r * 0.4f, py - r * 0.4f,
                                             theme.deep1, px + r, py + r, true));
    g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
    juce::Path ring;
    ring.addEllipse (px - r * 2.0f, py - r * 0.36f, r * 4.0f, r * 0.72f);
    ring.applyTransform (juce::AffineTransform::rotation (-0.35f, px, py));
    g.setColour (theme.light.withAlpha (0.75f));
    g.strokePath (ring, juce::PathStrokeType (2.0f));
}

//==============================================================================
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit KnobLookAndFeel (const Theme& t) : theme (t)
    {
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.92f));
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, t.main.withAlpha (0.5f));
        setColour (juce::TextEditor::backgroundColourId, t.deep1);
        setColour (juce::TextEditor::textColourId, juce::Colours::white);
        setColour (juce::TextEditor::highlightColourId, t.main);
        setColour (juce::TextEditor::outlineColourId, t.main.withAlpha (0.6f));
        setColour (juce::TextEditor::focusedOutlineColourId, t.light);
        setColour (juce::CaretComponent::caretColourId, juce::Colours::white);
        setColour (juce::TextButton::buttonColourId, t.deep2.brighter (0.2f));
        setColour (juce::TextButton::buttonOnColourId, t.main);
        setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ComboBox::backgroundColourId, t.deep1);
        setColour (juce::ComboBox::textColourId, juce::Colours::white);
        setColour (juce::ComboBox::outlineColourId, t.main.withAlpha (0.7f));
        setColour (juce::ComboBox::arrowColourId, t.light);
        setColour (juce::PopupMenu::backgroundColourId, t.deep1);
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, t.main);
        setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        setColour (juce::ToggleButton::tickColourId, t.light);
        setColour (juce::ToggleButton::tickDisabledColourId, t.light.withAlpha (0.4f));
    }

    juce::Font getLabelFont (juce::Label&) override { return makeFont (13.0f); }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        if (label.isBeingEdited())
            return;
        auto r = label.getLocalBounds().toFloat().reduced (8.0f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (theme.main.withAlpha (0.5f));
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.96f));
        g.setFont (makeFont (12.5f, juce::Font::bold));
        g.drawText (label.getText(), r.toNearestInt(), juce::Justification::centred, false);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        // resplandor
        const float glowR = radius * 1.35f;
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.38f), c.x, c.y,
                                                 theme.main.withAlpha (0.0f), c.x + glowR, c.y, true));
        g.fillEllipse (c.x - glowR, c.y - glowR, glowR * 2.0f, glowR * 2.0f);

        // marcas de la escala (se encienden hasta el valor actual)
        const int nt = 21;
        for (int i = 0; i < nt; ++i)
        {
            const float t = (float) i / (float) (nt - 1);
            const float a = startAngle + t * (endAngle - startAngle);
            const bool major = (i % 5 == 0);
            const float r0 = radius * 0.90f, r1 = radius * (major ? 1.0f : 0.95f);
            g.setColour (t <= sliderPos + 0.001f ? theme.light.withAlpha (0.95f) : juce::Colours::white.withAlpha (0.16f));
            g.drawLine (c.x + std::sin (a) * r0, c.y - std::cos (a) * r0,
                        c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, major ? 2.2f : 1.2f);
        }

        // arco de valor
        const float arcR = radius * 0.80f;
        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (theme.main.withAlpha (0.40f));
        g.strokePath (value, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (theme.light);
        g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // cuerpo metalico
        const float bodyR = radius * 0.62f;
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillEllipse (c.x - bodyR + 1.0f, c.y - bodyR + 4.0f, bodyR * 2.0f, bodyR * 2.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe4e4ee), c.x - bodyR * 0.7f, c.y - bodyR * 0.8f,
                                                 juce::Colour (0xff20202a), c.x + bodyR * 0.7f, c.y + bodyR * 0.9f, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        // estrias del borde (giran con la perilla)
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        for (int i = 0; i < 24; ++i)
        {
            const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 24.0f;
            g.drawLine (c.x + std::sin (a) * bodyR * 0.90f, c.y - std::cos (a) * bodyR * 0.90f,
                        c.x + std::sin (a) * bodyR * 0.99f, c.y - std::cos (a) * bodyR * 0.99f, 1.3f);
        }

        // tapa central
        const float capR = bodyR * 0.76f;
        g.setGradientFill (juce::ColourGradient (theme.deep2.brighter (0.8f), c.x - capR * 0.6f, c.y - capR * 0.8f,
                                                 theme.deep1.darker (0.7f), c.x + capR * 0.7f, c.y + capR * 0.9f, false));
        g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (theme.main.withAlpha (0.9f));
        g.drawEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, 1.6f);

        juce::Path shine;
        shine.addCentredArc (c.x, c.y, capR * 0.82f, capR * 0.82f, 0.0f, -2.5f, -0.9f, true);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.strokePath (shine, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // indicador
        const float sx = std::sin (angle), cy = -std::cos (angle);
        juce::Path ptr;
        ptr.startNewSubPath (c.x + sx * capR * 0.30f, c.y + cy * capR * 0.30f);
        ptr.lineTo (c.x + sx * capR * 0.88f, c.y + cy * capR * 0.88f);
        g.setColour (theme.main.withAlpha (0.45f));
        g.strokePath (ptr, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white);
        g.strokePath (ptr, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    Theme theme;
};

//==============================================================================
struct PillLabel : public juce::Label
{
    juce::Colour border { juce::Colours::white };

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (10.0f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (border);
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        g.setColour (findColour (juce::Label::textColourId));
        g.setFont (getFont());
        g.drawText (getText(), r.toNearestInt(), juce::Justification::centred, false);
    }
};

struct KnobHolder
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    PillLabel label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
// Medidores compartidos (el hilo de audio escribe, la interfaz lee)
struct Meters
{
    std::atomic<float> in { 0.0f }, out { 0.0f };

    static float mag (const juce::AudioBuffer<float>& b)
    {
        return b.getNumChannels() > 0 ? b.getMagnitude (0, b.getNumSamples()) : 0.0f;
    }
    void pushIn (const juce::AudioBuffer<float>& b)  { in.store (juce::jmax (in.load() * 0.85f, mag (b))); }
    void pushOut (const juce::AudioBuffer<float>& b) { out.store (juce::jmax (out.load() * 0.85f, mag (b))); }
};

//==============================================================================
// Medidor de nivel con segmentos (se mueve con el audio)
class LevelMeter : public juce::Component
{
public:
    LevelMeter (const std::atomic<float>* source, const Theme& t, juce::String lbl = {})
        : src (source), theme (t), label (std::move (lbl)) {}

    void tick()
    {
        const float v = src != nullptr ? src->load() : 0.0f;
        const float db = juce::jlimit (-60.0f, 3.0f, 20.0f * std::log10 (juce::jmax (v, 1.0e-6f)));
        const float target = (db + 60.0f) / 63.0f;
        level = target > level ? target : juce::jmax (0.0f, level - 0.035f);
        if (level >= peak)
        {
            peak = level;
            hold = 20;
        }
        else if (hold > 0)
            --hold;
        else
            peak = juce::jmax (level, peak - 0.015f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (label.isNotEmpty())
        {
            g.setColour (theme.light.withAlpha (0.9f));
            g.setFont (makeFont (10.5f, juce::Font::bold));
            g.drawText (label, r.removeFromLeft (28.0f).toNearestInt(), juce::Justification::centredLeft, false);
        }

        const int segs = 22;
        const float sw = r.getWidth() / (float) segs;
        for (int i = 0; i < segs; ++i)
        {
            const float t = ((float) i + 0.5f) / (float) segs;
            const juce::Colour c = t > 0.92f ? juce::Colour (0xffff4a4a)
                                             : (t > 0.75f ? juce::Colour (0xffffc84a) : theme.light.interpolatedWith (theme.main, t));
            g.setColour (t <= level ? c : juce::Colours::white.withAlpha (0.07f));
            g.fillRoundedRectangle (r.getX() + (float) i * sw, r.getY(), sw - 2.0f, r.getHeight(), 1.5f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.fillRect (r.getX() + peak * r.getWidth() - 1.0f, r.getY() - 1.0f, 2.0f, r.getHeight() + 2.0f);
    }

private:
    const std::atomic<float>* src;
    Theme theme;
    juce::String label;
    float level = 0.0f, peak = 0.0f;
    int hold = 0;
};

//==============================================================================
// Boton de encendido tipo LED
class LedButton : public juce::ToggleButton
{
public:
    explicit LedButton (const Theme& t) : theme (t) {}

    void paintButton (juce::Graphics& g, bool highlighted, bool) override
    {
        const auto r = getLocalBounds().toFloat();
        const auto c = r.getCentre();
        const float d = juce::jmin (r.getWidth(), r.getHeight()) - 6.0f;
        const bool on = getToggleState();

        if (on)
        {
            g.setGradientFill (juce::ColourGradient (theme.light.withAlpha (0.65f), c.x, c.y, theme.light.withAlpha (0.0f), c.x + d, c.y, true));
            g.fillEllipse (c.x - d, c.y - d, d * 2.0f, d * 2.0f);
        }
        g.setColour (on ? theme.light : juce::Colours::black.withAlpha (0.65f));
        g.fillEllipse (c.x - d * 0.5f, c.y - d * 0.5f, d, d);
        g.setColour (on ? juce::Colours::white : theme.main.withAlpha (0.6f));
        g.drawEllipse (c.x - d * 0.5f, c.y - d * 0.5f, d, d, highlighted ? 2.2f : 1.4f);
    }

private:
    Theme theme;
};

//==============================================================================
// Vista de forma de onda (con marcadores, cabezal y arrastre)
class WaveformView : public juce::Component
{
public:
    WaveformView (const Theme& t, juce::String ttl, juce::Colour waveCol)
        : theme (t), title (std::move (ttl)), wave (waveCol) {}

    void setPeaks (const std::vector<float>& p)
    {
        peaks = p;
        float m = 0.0f;
        for (float v : peaks)
            m = juce::jmax (m, v);
        norm = m > 1.0e-5f ? 1.0f / m : 1.0f;
        repaint();
    }

    void setMarkers (float a, float b)
    {
        if (std::abs (a - onsetFrac) > 1.0e-4f || std::abs (b - endFrac) > 1.0e-4f)
        {
            onsetFrac = a;
            endFrac = b;
            repaint();
        }
    }

    void setPlayhead (float f)
    {
        if (std::abs (f - head) > 5.0e-4f)
        {
            head = f;
            repaint();
        }
    }

    void setHighlight (bool h) { if (h != highlight) { highlight = h; repaint(); } }
    void setInfo (const juce::String& s) { if (s != info) { info = s; repaint(); } }
    void setEmptyText (const juce::String& a, const juce::String& b) { emptyMain = a; emptySub = b; repaint(); }
    void setHint (const juce::String& s) { hint = s; }
    bool hasData() const { return ! peaks.empty(); }

    std::function<void()> onDragOut;

    void mouseDown (const juce::MouseEvent&) override { dragStarted = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (onDragOut && ! peaks.empty() && ! dragStarted && e.getDistanceFromDragStart() > 8)
        {
            dragStarted = true;
            onDragOut();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        drawGlassPanel (g, r.reduced (1.0f), theme, 14.0f);
        if (highlight)
        {
            g.setColour (theme.light);
            g.drawRoundedRectangle (r.reduced (3.0f), 13.0f, 2.5f);
        }

        const auto area = r.reduced (16.0f, 0.0f).withTrimmedTop (26.0f).withTrimmedBottom (10.0f);
        const float cy = area.getCentreY();

        g.setFont (makeFont (11.5f, juce::Font::bold));
        g.setColour (theme.light);
        g.drawText (title, 18, 6, 360, 16, juce::Justification::centredLeft, false);
        g.setColour (theme.light.withAlpha (0.7f));
        g.drawText (info, getWidth() - 640, 6, 622, 16, juce::Justification::centredRight, false);

        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (area.getX(), cy, area.getRight(), cy, 1.0f);

        if (peaks.empty())
        {
            g.setColour (theme.light.withAlpha (0.95f));
            g.setFont (makeFont (17.0f, juce::Font::bold));
            g.drawText (emptyMain, area.withHeight (area.getHeight() * 0.55f).toNearestInt(), juce::Justification::centredBottom, false);
            g.setColour (theme.light.withAlpha (0.6f));
            g.setFont (makeFont (12.0f));
            g.drawText (emptySub, area.withTrimmedTop (area.getHeight() * 0.58f).toNearestInt(), juce::Justification::centredTop, false);
            return;
        }

        const int n = (int) peaks.size();
        const float bw = area.getWidth() / (float) n;

        if (onsetFrac >= 0.0f && endFrac > onsetFrac)
        {
            g.setColour (theme.main.withAlpha (0.20f));
            g.fillRect (area.getX() + onsetFrac * area.getWidth(), area.getY(),
                        (endFrac - onsetFrac) * area.getWidth(), area.getHeight());
        }

        for (int i = 0; i < n; ++i)
        {
            const float f = (float) i / (float) n;
            const bool inSyl = onsetFrac >= 0.0f && f >= onsetFrac && f <= endFrac;
            const float a = juce::jmax (0.012f, peaks[(size_t) i] * norm) * area.getHeight() * 0.5f;
            g.setColour (inSyl ? theme.light : wave.withAlpha (0.78f));
            g.fillRoundedRectangle (area.getX() + (float) i * bw, cy - a, juce::jmax (1.0f, bw * 0.72f), a * 2.0f, 1.0f);
        }

        if (onsetFrac >= 0.0f)
        {
            const float x = area.getX() + onsetFrac * area.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillRect (x - 1.0f, area.getY(), 2.0f, area.getHeight());
            g.setFont (makeFont (10.0f, juce::Font::bold));
            g.drawText ("1a SILABA", (int) x + 4, (int) area.getY(), 80, 12, juce::Justification::centredLeft, false);
        }

        if (head >= 0.0f)
        {
            const float x = area.getX() + head * area.getWidth();
            g.setColour (juce::Colour (0xffff5577));
            g.fillRect (x - 1.0f, area.getY() - 4.0f, 2.0f, area.getHeight() + 8.0f);
        }

        if (hint.isNotEmpty())
        {
            g.setColour (theme.light.withAlpha (0.55f));
            g.setFont (makeFont (10.5f));
            g.drawText (hint, getWidth() - 400, getHeight() - 18, 384, 14, juce::Justification::centredRight, false);
        }
    }

private:
    Theme theme;
    juce::String title, info, emptyMain, emptySub, hint;
    juce::Colour wave;
    std::vector<float> peaks;
    float norm = 1.0f, onsetFrac = -1.0f, endFrac = -1.0f, head = -1.0f;
    bool highlight = false, dragStarted = false;
};

//==============================================================================
// Base de todas las interfaces: fondo en cache (rapido) + capa animada (viva)
class GalaxyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    GalaxyEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s, Theme t, int numColumns,
                  int width = 700, int height = 440)
        : juce::AudioProcessorEditor (p),
          state (s),
          theme (std::move (t)),
          laf (theme),
          columns (numColumns)
    {
        setSize (width, height);
        startTimerHz (30);
    }

    ~GalaxyEditor() override
    {
        stopTimer();
        for (auto& k : knobs)
            k->slider.setLookAndFeel (nullptr);
    }

    KnobHolder& addKnob (const juce::String& paramID, const juce::String& name)
    {
        auto k = std::make_unique<KnobHolder>();
        k->slider.setLookAndFeel (&laf);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);

        k->label.border = theme.main.withAlpha (0.6f);
        k->label.setText (name, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setColour (juce::Label::textColourId, theme.light);
        k->label.setFont (makeFont (13.0f, juce::Font::bold));

        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, k->slider);

        auto& ref = *k;
        knobs.push_back (std::move (k));
        resized();
        return ref;
    }

    void resized() override
    {
        cache = juce::Image();

        const int n = (int) knobs.size();
        if (n == 0)
            return;

        auto area = getKnobArea();
        const int rows = (n + columns - 1) / columns;
        const int cw = area.getWidth() / columns;
        const int ch = area.getHeight() / rows;

        for (int i = 0; i < n; ++i)
        {
            const int col = i % columns;
            const int row = i / columns;
            auto cell = juce::Rectangle<int> (area.getX() + col * cw, area.getY() + row * ch, cw, ch).reduced (4);
            knobs[(size_t) i]->label.setBounds (cell.removeFromTop (20));
            knobs[(size_t) i]->slider.setBounds (cell);
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (! cache.isValid() || cache.getWidth() != getWidth() || cache.getHeight() != getHeight())
        {
            cache = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
            juce::Graphics cg (cache);
            drawStatic (cg);
        }
        g.drawImageAt (cache, 0, 0);
        drawLive (g);
        drawHeader (g);
    }

protected:
    // llamada 30 veces por segundo (hilo de mensajes): aqui las interfaces se actualizan
    virtual void tick() {}

    // evita que el temporizador llame a una interfaz a medio destruir
    void stopAnimation() { stopTimer(); }

    virtual juce::Rectangle<int> getKnobArea() const
    {
        auto a = getLocalBounds().reduced (18, 0);
        a.removeFromTop (78);
        a.removeFromBottom (14);
        return a;
    }

    // fondo (se dibuja una vez y se guarda)
    virtual void drawStatic (juce::Graphics& g)
    {
        const float w = (float) getWidth();
        const float h = (float) getHeight();
        drawBackdrop (g, w, h, theme, true);
        drawPlanet (g, w - 72.0f, 46.0f, 22.0f, theme);
        drawKnobPanel (g);
    }

    // capa animada (cada fotograma)
    virtual void drawLive (juce::Graphics& g) { drawLiveSky (g); }

    void drawKnobPanel (juce::Graphics& g)
    {
        drawGlassPanel (g, getKnobArea().toFloat().expanded (6.0f, 2.0f), theme, 16.0f);
    }

    void drawLiveSky (juce::Graphics& g)
    {
        const float w = (float) getWidth();

        // estrellas que parpadean en el encabezado
        juce::Random rng (99);
        for (int i = 0; i < 26; ++i)
        {
            const float x = rng.nextFloat() * w;
            const float y = 4.0f + rng.nextFloat() * 66.0f;
            const float ph = rng.nextFloat() * 6.2831853f;
            const float a = 0.2f + 0.8f * (0.5f + 0.5f * std::sin (animPhase * 2.6f + ph));
            drawSparkle (g, { x, y }, 1.8f + 3.2f * a, juce::Colours::white.withAlpha (a * 0.85f));
        }

        // estrella fugaz
        const float cyc = std::fmod (animPhase * 0.7f, 7.0f);
        if (cyc < 0.9f)
        {
            const float u = cyc / 0.9f;
            const float x0 = w * 0.15f + u * w * 0.55f;
            const float y0 = 6.0f + u * 56.0f;
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f), x0, y0,
                                                     juce::Colours::white.withAlpha (0.0f), x0 - 70.0f, y0 - 24.0f, false));
            g.drawLine (x0, y0, x0 - 70.0f, y0 - 24.0f, 2.0f);
        }

        // pulso del planeta con el nivel de audio
        const float pulse = 0.5f + 0.5f * std::sin (animPhase * 2.0f);
        const float a = juce::jlimit (0.0f, 0.55f, 0.08f + 0.10f * pulse + level * 1.4f);
        g.setGradientFill (juce::ColourGradient (theme.light.withAlpha (a), w - 72.0f, 46.0f,
                                                 theme.light.withAlpha (0.0f), w - 72.0f + 52.0f, 46.0f, true));
        g.fillEllipse (w - 72.0f - 52.0f, 46.0f - 52.0f, 104.0f, 104.0f);
    }

    virtual void drawHeader (juce::Graphics& g)
    {
        const float w = (float) getWidth();

        g.setFont (makeFont (38.0f, juce::Font::bold));
        for (int i = 5; i >= 1; --i)
        {
            g.setColour (theme.main.withAlpha (0.10f));
            g.drawText (theme.title, juce::Rectangle<int> (28 - i, 12 - i, 480 + 2 * i, 46 + 2 * i), juce::Justification::centredLeft);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, 0.0f, 14.0f, theme.light, 0.0f, 56.0f, false));
        g.drawText (theme.title, 28, 12, 480, 46, juce::Justification::centredLeft);

        g.setFont (makeFont (12.5f));
        g.setColour (theme.light.withAlpha (0.85f));
        g.drawText (theme.subtitle, 30, 55, 520, 16, juce::Justification::centredLeft);

        juce::ColourGradient line (theme.light.withAlpha (0.0f), 20.0f, 0.0f, theme.light.withAlpha (0.0f), w - 20.0f, 0.0f, false);
        line.addColour (0.5, theme.light.withAlpha (0.6f));
        g.setGradientFill (line);
        g.fillRect (20.0f, 75.0f, w - 40.0f, 1.5f);
    }

    juce::AudioProcessorValueTreeState& state;
    Theme theme;
    KnobLookAndFeel laf;
    int columns;
    std::vector<std::unique_ptr<KnobHolder>> knobs;
    const std::atomic<float>* levelSource = nullptr;
    float animPhase = 0.0f, level = 0.0f;

private:
    void timerCallback() override
    {
        animPhase += 0.033f;
        const float target = levelSource != nullptr ? levelSource->load() : 0.0f;
        level += (juce::jmin (1.0f, target) - level) * 0.3f;
        tick();
        repaint (0, 0, getWidth(), 80);
    }

    juce::Image cache;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GalaxyEditor)
};

} // namespace galaxy
