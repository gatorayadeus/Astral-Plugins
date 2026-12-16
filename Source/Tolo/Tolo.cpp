#include "Tolo.h"

using namespace galaxy;

//==============================================================================
// Editor: estudio con un tololoche gigante al centro
//==============================================================================
class ToloEditor : public GalaxyEditor
{
public:
    explicit ToloEditor (ToloProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 2, 900, 560), proc (p)
    {
        levelSource = &p.meters.out;

        const char* ids[]   = { "tune", "decay", "bright", "pluck", "hard", "body", "size", "thump",
                                "pop", "sub", "buzz", "mute", "tone", "room", "vel", "output" };
        const char* names[] = { "TUNE", "DECAY", "BRIGHT", "PLUCK POS", "ATTACK", "BODY", "BODY SIZE", "THUMP",
                                "POP", "SUB", "BUZZ", "MUTE", "TONE", "ROOM", "VELOCITY", "OUTPUT" };
        for (int i = 0; i < 16; ++i)
            addKnob (ids[i], names[i]);

        resized();
    }

    ~ToloEditor() override { stopAnimation(); }

    void resized() override
    {
        GalaxyEditor::resized();
        const int cw = 108, ch = 118, y0 = 74;
        const int leftX = 18, rightX = getWidth() - 18 - 2 * cw;

        for (int i = 0; i < (int) knobs.size(); ++i)
        {
            const int group = i < 8 ? 0 : 1;
            const int k = i % 8;
            const int x = (group == 0 ? leftX : rightX) + (k % 2) * cw;
            const int y = y0 + (k / 2) * ch;
            knobs[(size_t) i]->label.setBounds (x, y, cw, 18);
            knobs[(size_t) i]->slider.setBounds (x, y + 18, cw, ch - 20);
        }
    }

protected:
    void tick() override
    {
        act += (proc.activity.load() - act) * 0.4f;
        const int cx = getWidth() / 2;
        repaint (cx - 170, 20, 340, getHeight() - 20);
    }

    void drawHeader (juce::Graphics&) override {}

    void drawStatic (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;

        // pared calida
        g.setGradientFill (juce::ColourGradient (theme.deep2.brighter (0.2f), 0.0f, 0.0f, theme.deep1, 0.0f, h, false));
        g.fillAll();

        // paneles acusticos
        drawFoam (g, { 0.0f, 0.0f, 250.0f, h * 0.80f });
        drawFoam (g, { w - 250.0f, 0.0f, 250.0f, h * 0.80f });
        g.setGradientFill (juce::ColourGradient (theme.deep1.withAlpha (0.0f), 250.0f, 0.0f, theme.deep1.withAlpha (0.65f), 330.0f, 0.0f, false));
        g.fillRect (250.0f, 0.0f, w - 500.0f, h * 0.80f);
        g.setColour (theme.deep1.withAlpha (0.45f));
        g.fillRect (0.0f, 0.0f, 250.0f, h * 0.80f);
        g.fillRect (w - 250.0f, 0.0f, 250.0f, h * 0.80f);

        // resplandor de la pared detras del bajo
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.40f), cx, 250.0f, theme.main.withAlpha (0.0f), cx + 280.0f, 250.0f, true));
        g.fillEllipse (cx - 280.0f, -30.0f, 560.0f, 560.0f);

        // piso de madera
        const float floorY = h * 0.80f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5b2f12), 0.0f, floorY, juce::Colour (0xff23100a), 0.0f, h, false));
        g.fillRect (0.0f, floorY, w, h - floorY);
        g.setColour (juce::Colour (0xff1a0a05).withAlpha (0.7f));
        for (int i = 0; i < 9; ++i)
            g.drawLine (cx + ((float) i - 4.0f) * 34.0f, floorY, cx + ((float) i - 4.0f) * 150.0f, h, 1.2f);
        g.drawLine (0.0f, floorY, w, floorY, 2.0f);
        g.drawLine (0.0f, floorY + 24.0f, w, floorY + 24.0f, 1.0f);

        // tapete
        g.setColour (juce::Colour (0xff7c1d1d).withAlpha (0.85f));
        g.fillEllipse (cx - 190.0f, h - 78.0f, 380.0f, 58.0f);
        g.setColour (theme.light.withAlpha (0.6f));
        g.drawEllipse (cx - 190.0f, h - 78.0f, 380.0f, 58.0f, 2.0f);
        g.drawEllipse (cx - 160.0f, h - 72.0f, 320.0f, 46.0f, 1.0f);

        // cono de luz
        juce::Path cone;
        cone.addTriangle (cx - 22.0f, 0.0f, cx + 22.0f, 0.0f, cx + 250.0f, h);
        cone.addTriangle (cx - 22.0f, 0.0f, cx - 250.0f, h, cx + 250.0f, h);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), cx, 0.0f, juce::Colours::white.withAlpha (0.0f), cx, h, false));
        g.fillPath (cone);

        // lamparas colgantes
        for (int side = -1; side <= 1; side += 2)
        {
            const float lx = cx + (float) side * 215.0f;
            g.setColour (juce::Colour (0xff0d0805));
            g.drawLine (lx, 0.0f, lx, 92.0f, 2.0f);
            g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.55f), lx, 110.0f, theme.main.withAlpha (0.0f), lx + 120.0f, 110.0f, true));
            g.fillEllipse (lx - 120.0f, -10.0f, 240.0f, 240.0f);
            juce::Path shade;
            shade.addTriangle (lx - 12.0f, 92.0f, lx + 12.0f, 92.0f, lx + 34.0f, 124.0f);
            shade.addTriangle (lx - 12.0f, 92.0f, lx - 34.0f, 124.0f, lx + 34.0f, 124.0f);
            g.setColour (juce::Colour (0xff3a1d0c));
            g.fillPath (shade);
            g.setColour (theme.light);
            g.fillEllipse (lx - 10.0f, 118.0f, 20.0f, 10.0f);
        }

        // paneles de cristal detras de las perillas
        const float pw = 2.0f * 108.0f + 16.0f, ph = 4.0f * 118.0f + 10.0f;
        drawGlassPanel (g, { 10.0f, 68.0f, pw, ph }, theme, 16.0f);
        drawGlassPanel (g, { w - 10.0f - pw, 68.0f, pw, ph }, theme, 16.0f);

        // microfono con filtro anti-pop
        const float mx = cx + 150.0f;
        g.setColour (juce::Colour (0xff111111));
        g.drawLine (mx, 330.0f, mx, floorY + 20.0f, 3.0f);
        g.drawLine (mx - 20.0f, floorY + 20.0f, mx + 20.0f, floorY + 20.0f, 3.0f);
        g.drawLine (mx, 330.0f, mx - 38.0f, 300.0f, 3.0f);
        g.setColour (juce::Colour (0xff222222));
        g.fillEllipse (mx - 56.0f, 270.0f, 36.0f, 36.0f);
        g.setColour (theme.light.withAlpha (0.5f));
        g.drawEllipse (mx - 56.0f, 270.0f, 36.0f, 36.0f, 1.5f);

        drawBass (g, cx);
    }

    void drawLive (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;

        // letrero de neon (parpadea un poco)
        const float flick = 0.85f + 0.15f * std::sin (animPhase * 13.0f) * std::sin (animPhase * 3.1f);
        g.setFont (makeFont (46.0f, juce::Font::bold));
        for (int i = 6; i >= 1; --i)
        {
            g.setColour (theme.main.withAlpha (0.07f * flick));
            g.drawText ("TOLO", juce::Rectangle<int> ((int) cx - 150 - i, 8 - i, 300 + 2 * i, 58 + 2 * i), juce::Justification::centred);
        }
        g.setColour (juce::Colour (0xffffe9c2).withAlpha (flick));
        g.drawText ("TOLO", (int) cx - 150, 8, 300, 58, juce::Justification::centred);
        g.setFont (makeFont (11.5f));
        g.setColour (theme.light.withAlpha (0.85f));
        g.drawText (theme.subtitle, (int) cx - 160, 62, 320, 14, juce::Justification::centred);

        // particulas de polvo en el cono de luz
        for (int i = 0; i < 26; ++i)
        {
            const float t = std::fmod (animPhase * 0.12f + (float) i * 0.137f, 1.0f);
            const float x = cx + std::sin ((float) i * 2.3f + animPhase * 0.4f) * (30.0f + t * 150.0f);
            const float y = h * 0.78f - t * h * 0.72f;
            g.setColour (theme.light.withAlpha (0.10f + 0.35f * std::sin (t * 3.1415f)));
            g.fillEllipse (x, y, 2.0f, 2.0f);
        }

        // cuerdas: vibran cuando suena una nota
        const float nutX[4] = { -9.0f, -3.0f, 3.0f, 9.0f };
        const float brX[4]  = { -24.0f, -8.0f, 8.0f, 24.0f };
        for (int s = 0; s < 4; ++s)
        {
            juce::Path str;
            const float x0 = cx + nutX[s], y0 = 94.0f, x1 = cx + brX[s], y1 = 466.0f;
            const int segs = 28;
            for (int i = 0; i <= segs; ++i)
            {
                const float u = (float) i / (float) segs;
                const float shape = std::sin (u * astral::kPi);
                const float off = act * 4.5f * shape * std::sin (animPhase * (46.0f + 12.0f * (float) s) + u * 9.0f);
                const float px = x0 + (x1 - x0) * u + off;
                const float py = y0 + (y1 - y0) * u;
                if (i == 0)
                    str.startNewSubPath (px, py);
                else
                    str.lineTo (px, py);
            }
            g.setColour (juce::Colour (0xffe6e0d2).withAlpha (0.9f));
            g.strokePath (str, juce::PathStrokeType (1.2f + 0.35f * (float) (3 - s)));
        }
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xffffa31a);
        t.light    = juce::Colour (0xffffd699);
        t.deep1    = juce::Colour (0xff1a0d05);
        t.deep2    = juce::Colour (0xff4a2410);
        t.title    = "TOLO";
        t.subtitle = "TOLOLOCHE BASS  -  ASTRAL STUDIO";
        return t;
    }

    void drawFoam (juce::Graphics& g, juce::Rectangle<float> area)
    {
        const float s = 34.0f;
        for (float y = area.getY(); y < area.getBottom(); y += s)
            for (float x = area.getX(); x < area.getRight(); x += s)
            {
                juce::Rectangle<float> r (x, y, s, s);
                g.setColour (juce::Colour (0xff1c0f0a).withAlpha (0.85f));
                g.fillRect (r.reduced (1.5f));
                juce::Path p1, p2;
                p1.addTriangle (r.getX() + 2, r.getBottom() - 2, r.getRight() - 2, r.getBottom() - 2, r.getCentreX(), r.getCentreY());
                p2.addTriangle (r.getX() + 2, r.getY() + 2, r.getRight() - 2, r.getY() + 2, r.getCentreX(), r.getCentreY());
                g.setColour (juce::Colour (0xff3a2116).withAlpha (0.9f));
                g.fillPath (p1);
                g.setColour (juce::Colour (0xff0f0705).withAlpha (0.9f));
                g.fillPath (p2);
            }
    }

    void drawBass (juce::Graphics& g, float cx)
    {
        const juce::Colour woodLight (0xffd9822b), woodDark (0xff5c2a0e), ebony (0xff140b07);

        // brazo y diapason
        juce::Path neck;
        neck.startNewSubPath (cx - 11.0f, 92.0f);
        neck.lineTo (cx + 11.0f, 92.0f);
        neck.lineTo (cx + 19.0f, 330.0f);
        neck.lineTo (cx - 19.0f, 330.0f);
        neck.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1a12), cx - 20.0f, 0.0f, ebony, cx + 20.0f, 0.0f, false));
        g.fillPath (neck);

        // clavijero y voluta
        g.setColour (woodDark);
        g.fillRoundedRectangle (cx - 15.0f, 56.0f, 30.0f, 40.0f, 6.0f);
        g.setColour (woodLight);
        g.fillEllipse (cx - 17.0f, 22.0f, 34.0f, 34.0f);
        g.setColour (woodDark);
        g.drawEllipse (cx - 17.0f, 22.0f, 34.0f, 34.0f, 2.5f);
        g.drawEllipse (cx - 9.0f, 30.0f, 18.0f, 18.0f, 2.0f);
        for (int i = 0; i < 4; ++i)
        {
            const float py = 62.0f + (float) i * 9.0f;
            const float dir = (i % 2 == 0) ? -1.0f : 1.0f;
            g.setColour (juce::Colour (0xff100905));
            g.fillRoundedRectangle (cx + dir * 22.0f - 4.0f, py - 3.0f, 8.0f, 7.0f, 2.0f);
        }

        // cuerpo (dos "panzas")
        juce::Path bodyPath;
        bodyPath.addEllipse (cx - 62.0f, 242.0f, 124.0f, 116.0f);
        bodyPath.addEllipse (cx - 92.0f, 338.0f, 184.0f, 164.0f);
        g.setGradientFill (juce::ColourGradient (woodLight, cx - 90.0f, 280.0f, woodDark, cx + 90.0f, 500.0f, false));
        g.fillPath (bodyPath);

        // veta de la madera (recortada al cuerpo)
        g.saveState();
        g.reduceClipRegion (bodyPath, juce::AffineTransform());
        for (int i = 0; i < 28; ++i)
        {
            const float gy = 240.0f + (float) i * 9.5f;
            juce::Path grain;
            grain.startNewSubPath (cx - 100.0f, gy);
            grain.cubicTo (cx - 40.0f, gy - 7.0f + (float) (i % 3) * 5.0f, cx + 40.0f, gy + 8.0f - (float) (i % 2) * 6.0f, cx + 100.0f, gy + 2.0f);
            g.setColour (juce::Colours::black.withAlpha (0.07f + 0.05f * (float) (i % 3)));
            g.strokePath (grain, juce::PathStrokeType (1.3f));
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), cx - 60.0f, 380.0f, juce::Colours::white.withAlpha (0.0f), cx + 10.0f, 440.0f, true));
        g.fillEllipse (cx - 100.0f, 330.0f, 120.0f, 150.0f);
        g.restoreState();

        g.setColour (juce::Colour (0xff2b1206));
        g.strokePath (bodyPath, juce::PathStrokeType (3.0f));

        // efes
        for (int side = -1; side <= 1; side += 2)
        {
            const float fx = cx + (float) side * 40.0f;
            juce::Path f;
            f.startNewSubPath (fx - (float) side * 4.0f, 372.0f);
            f.cubicTo (fx + (float) side * 8.0f, 386.0f, fx - (float) side * 8.0f, 406.0f, fx + (float) side * 2.0f, 424.0f);
            g.setColour (ebony);
            g.strokePath (f, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.fillEllipse (fx - (float) side * 4.0f - 3.0f, 369.0f, 6.0f, 6.0f);
            g.fillEllipse (fx + (float) side * 2.0f - 3.0f, 421.0f, 6.0f, 6.0f);
        }

        // puente y cordal
        g.setColour (juce::Colour (0xffe8c58a));
        g.fillRoundedRectangle (cx - 36.0f, 392.0f, 72.0f, 9.0f, 3.0f);
        g.fillRect (cx - 30.0f, 400.0f, 7.0f, 8.0f);
        g.fillRect (cx + 23.0f, 400.0f, 7.0f, 8.0f);
        juce::Path tail;
        tail.addTriangle (cx - 26.0f, 462.0f, cx + 26.0f, 462.0f, cx, 500.0f);
        g.setColour (ebony);
        g.fillPath (tail);

        // espiga
        g.setColour (juce::Colour (0xffbfbfbf));
        g.drawLine (cx, 502.0f, cx, 548.0f, 4.0f);
    }

    ToloProcessor& proc;
    float act = 0.0f;
};

//==============================================================================
// Procesador
//==============================================================================
ToloProcessor::ToloProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ToloProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("tune",   "Tune",       -100.0f, 100.0f, 0.0f,   " ct"));
    layout.add (makeFloat ("decay",  "Decay",      0.2f,    6.0f,   1.4f,   " s", 1));
    layout.add (makeFloat ("bright", "Bright",     0.0f,    100.0f, 18.0f,  " %"));
    layout.add (makeFloat ("pluck",  "Pluck Pos",  5.0f,    50.0f,  22.0f,  " %"));
    layout.add (makeFloat ("hard",   "Attack",     0.0f,    100.0f, 30.0f,  " %"));
    layout.add (makeFloat ("body",   "Body",       0.0f,    100.0f, 85.0f,  " %"));
    layout.add (makeFloat ("size",   "Body Size",  70.0f,   130.0f, 100.0f, " %"));
    layout.add (makeFloat ("thump",  "Thump",      0.0f,    100.0f, 55.0f,  " %"));
    layout.add (makeFloat ("pop",    "Pop",        0.0f,    100.0f, 35.0f,  " %"));
    layout.add (makeFloat ("sub",    "Sub",        0.0f,    100.0f, 35.0f,  " %"));
    layout.add (makeFloat ("buzz",   "Buzz",       0.0f,    100.0f, 12.0f,  " %"));
    layout.add (makeFloat ("mute",   "Mute",       0.0f,    100.0f, 55.0f,  " %"));
    layout.add (makeFloat ("tone",   "Tone",       500.0f,  20000.0f, 2400.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("room",   "Room",       0.0f,    100.0f, 15.0f,  " %"));
    layout.add (makeFloat ("vel",    "Velocity",   0.0f,    100.0f, 70.0f,  " %"));
    layout.add (makeFloat ("output", "Output",     -24.0f,  12.0f,  0.0f,   " dB", 1));
    return layout;
}

void ToloProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& v : voices)
    {
        v.line.assign ((size_t) (sr / 20.0) + 16, 0.0f);
        v.active = v.releasing = false;
        v.note = -1;
        v.amp = 0.0f;
    }
    for (auto& b : body)
        b.reset();
    toneFilter.reset();
    lowBoost.reset();
    reverb.setSampleRate (sr);
    reverb.reset();
    activity.store (0.0f);
}

bool ToloProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ToloProcessor::noteOn (int note, float velocity)
{
    // buscar una voz libre, o robar la mas antigua
    Voice* v = nullptr;
    for (auto& c : voices)
        if (! c.active)
        {
            v = &c;
            break;
        }
    if (v == nullptr)
    {
        v = &voices[0];
        for (auto& c : voices)
            if (c.age < v->age)
                v = &c;
    }
    if (v->line.size() < 16)
        return;

    const float freq = astral::midiToHz ((float) note + pTune / 100.0f);
    const float total = (float) sampleRate / juce::jmax (20.0f, freq);
    const float k = juce::jlimit (0.28f, 1.0f, 1.0f - pBright * 0.72f);   // poco brillo = mas filtrado en cada vuelta

    const float D = total - 0.5f * k;
    int N = (int) D;
    float frac = D - (float) N;
    if (frac < 0.3f)
    {
        N -= 1;
        frac += 1.0f;
    }
    N = juce::jlimit (4, (int) v->line.size() - 2, N);

    v->N = N;
    v->k = k;
    v->apA = (1.0f - frac) / (1.0f + frac);
    v->apX = v->apY = 0.0f;
    v->prev = 0.0f;
    v->w = 0;

    // cuerda: ganancia por vuelta para lograr el "decay" pedido (-60 dB)
    const float loops = juce::jmax (0.05f, pDecay) * freq;
    v->g = juce::jlimit (0.5f, 0.99995f, std::exp (std::log (0.001f) / loops));
    v->relG = 0.88f + 0.10f * (1.0f - pMute);

    // excitacion: desplazamiento triangular (pulgar tirando de la cuerda), suavizado segun la dureza
    const int pos = juce::jlimit (2, N - 2, (int) (pPluck * (float) N));
    for (int i = 0; i < N; ++i)
        v->line[(size_t) i] = i < pos ? (float) i / (float) pos : (float) (N - 1 - i) / (float) (N - 1 - pos);

    const float c = 0.10f + 0.85f * pHard;
    float lp = 0.0f, mean = 0.0f;
    for (int i = 0; i < N; ++i)
    {
        lp += c * (v->line[(size_t) i] - lp);
        v->line[(size_t) i] = lp;
        mean += lp;
    }
    mean /= (float) N;

    float peak = 1.0e-6f;
    for (int i = 0; i < N; ++i)
    {
        v->line[(size_t) i] -= mean;
        peak = juce::jmax (peak, std::abs (v->line[(size_t) i]));
    }
    const float vel = (1.0f - pVel) + pVel * velocity;
    const float scale = 0.9f * vel / peak;
    for (int i = 0; i < N; ++i)
        v->line[(size_t) i] *= scale;

    // "tum" grave de la pulsacion, "pop" de la cuerda y sub-fundamental
    v->knock = pKnock * vel;
    v->knockLp = 0.0f;
    v->pop = pPop * vel;
    v->popHp = v->popLp = 0.0f;
    v->subPhase = 0.0f;
    v->subInc = astral::kTwoPi * freq / (float) sampleRate;
    v->subAmp = pSub * vel * 0.8f;
    v->subDecay = std::exp (-1.0f / (juce::jmax (0.15f, pDecay * 0.55f) * (float) sampleRate));

    v->note = note;
    v->active = true;
    v->releasing = false;
    v->amp = 1.0f;
    v->age = ++counter;

    activity.store (juce::jmin (1.0f, 0.4f + vel * 0.6f));
}

void ToloProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && ! v.releasing && v.note == note)
            v.releasing = true;
}

void ToloProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (buffer.getNumChannels() < 2)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    pTune   = get ("tune");
    pDecay  = get ("decay");
    pBright = get ("bright") * 0.01f;
    pPluck  = get ("pluck") * 0.01f;
    pHard   = get ("hard") * 0.01f;
    pKnock  = get ("thump") * 0.01f;
    pPop    = get ("pop") * 0.01f;
    pSub    = get ("sub") * 0.01f;
    pMute   = get ("mute") * 0.01f;
    pVel    = get ("vel") * 0.01f;

    const float bodyAmt = get ("body") * 0.01f;
    const float bodySize = get ("size") * 0.01f;
    const float buzz = get ("buzz") * 0.01f;
    const float toneHz = get ("tone");
    const float room = get ("room") * 0.01f;
    const float outG = astral::dbToGain (get ("output"));

    // resonancias de la caja (escalan con el tamano del instrumento)
    static const float bodyFreq[5] = { 55.0f, 82.0f, 120.0f, 190.0f, 320.0f };
    static const float bodyQ[5]    = { 5.0f, 5.0f, 4.0f, 3.0f, 2.5f };
    static const float bodyG[5]    = { 1.2f, 1.0f, 0.8f, 0.5f, 0.3f };
    for (int i = 0; i < 5; ++i)
        body[(size_t) i].bandpass (sampleRate, bodyFreq[i] / bodySize, bodyQ[i]);
    lowBoost.lowShelf (sampleRate, 110.0f, 3.0f + 4.0f * bodyAmt);
    toneFilter.lowpass (sampleRate, toneHz, 0.707f);

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.55f;
    rp.damping = 0.5f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const float knockDecay = std::exp (-1.0f / (0.060f * (float) sampleRate));
    const float knockCoef = 1.0f - std::exp (-astral::kTwoPi * 140.0f / (float) sampleRate);
    const float popDecay = std::exp (-1.0f / (0.016f * (float) sampleRate));
    const float popHpCoef = 1.0f - std::exp (-astral::kTwoPi * 700.0f / (float) sampleRate);
    const float popLpCoef = 1.0f - std::exp (-astral::kTwoPi * 3200.0f / (float) sampleRate);
    const float buzzG = 1.0f + buzz * 5.0f;

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();

    auto it = midi.begin();
    bool anyActive = false;

    for (int i = 0; i < n; ++i)
    {
        while (it != midi.end() && (*it).samplePosition <= i)
        {
            const auto msg = (*it).getMessage();
            if (msg.isNoteOn())
                noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff())
                noteOff (msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
                for (auto& v : voices)
                    if (v.active)
                        v.releasing = true;
            ++it;
        }

        float sum = 0.0f;
        for (auto& v : voices)
        {
            if (! v.active)
                continue;

            // cuerda (Karplus-Strong con filtro de perdidas y all-pass para afinar)
            const float s = v.line[(size_t) v.w];
            const float f = s * (1.0f - v.k) + 0.5f * v.k * (s + v.prev);
            v.prev = s;
            const float y = v.apA * f + v.apX - v.apA * v.apY;
            v.apX = f;
            v.apY = y;
            v.line[(size_t) v.w] = y * v.g * (v.releasing ? v.relG : 1.0f);
            if (++v.w >= v.N)
                v.w = 0;

            float out = y;

            // sub-fundamental (le da peso de contrabajo)
            if (v.subAmp > 1.0e-4f)
            {
                out += std::sin (v.subPhase) * v.subAmp;
                v.subPhase += v.subInc;
                if (v.subPhase > astral::kTwoPi)
                    v.subPhase -= astral::kTwoPi;
                v.subAmp *= v.releasing ? v.subDecay * v.subDecay * v.subDecay : v.subDecay;
            }

            // "tum" grave de la pulsacion
            if (v.knock > 1.0e-4f)
            {
                const float nz = rng.nextFloat() * 2.0f - 1.0f;
                v.knockLp += knockCoef * (nz - v.knockLp);
                out += v.knockLp * v.knock * 3.0f;
                v.knock *= knockDecay;
            }

            // "pop" de la cuerda contra el diapason
            if (v.pop > 1.0e-4f)
            {
                const float nz = rng.nextFloat() * 2.0f - 1.0f;
                v.popHp += popHpCoef * (nz - v.popHp);
                const float hp = nz - v.popHp;
                v.popLp += popLpCoef * (hp - v.popLp);
                out += v.popLp * v.pop * 1.6f;
                v.pop *= popDecay;
            }
            sum += out;

            v.amp = juce::jmax (std::abs (y), v.amp * 0.9997f);
            if (v.amp < 2.0e-5f && v.knock < 1.0e-4f && v.subAmp < 1.0e-4f && v.pop < 1.0e-4f)
                v.active = false;
            else
                anyActive = true;
        }

        // caja del instrumento
        float bodySum = 0.0f;
        for (int b = 0; b < 5; ++b)
            bodySum += body[(size_t) b].process (sum) * bodyG[b];
        float m = lowBoost.process (sum + bodyAmt * bodySum * 2.2f);

        // "buzz" de la cuerda contra el diapason
        if (buzz > 0.001f)
            m = std::tanh (m * buzzG) / std::sqrt (buzzG);

        m = toneFilter.process (m);

        float rl = m, rr = m;
        reverb.processStereo (&rl, &rr, 1);

        l[i] = (m + rl * room * 0.5f) * outG * 1.4f;
        r[i] = (m + rr * room * 0.5f) * outG * 1.4f;
    }

    float cur = activity.load() * 0.96f;
    if (anyActive)
        cur = juce::jmax (cur, 0.15f);
    activity.store (cur);
    meters.pushOut (buffer);
}

juce::AudioProcessorEditor* ToloProcessor::createEditor()
{
    return new ToloEditor (*this);
}

void ToloProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ToloProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ToloProcessor();
}
#endif
