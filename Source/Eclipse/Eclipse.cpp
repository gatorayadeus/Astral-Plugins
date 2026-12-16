#include "Eclipse.h"

using namespace galaxy;

namespace
{
const char* const kIds[EclipseProcessor::kNumParams] = { "wow", "flutter", "drive", "tone", "noise", "crackle", "bits", "rate", "mix", "output" };

struct Preset
{
    const char* name;
    float v[EclipseProcessor::kNumParams];   // wow, flutter, drive, tone, hiss, crackle, bits, rate, mix, output
};

const Preset kPresets[EclipseProcessor::kNumPresets] = {
    { "Clean Tape",     { 10.0f, 8.0f,  25.0f, 12000.0f, 6.0f,  0.0f,  16.0f, 1.0f, 100.0f,  0.0f } },
    { "Old Cassette",   { 45.0f, 35.0f, 50.0f, 5500.0f,  25.0f, 5.0f,  12.0f, 1.0f, 100.0f, -1.0f } },
    { "Dusty Vinyl",    { 25.0f, 12.0f, 35.0f, 7500.0f,  12.0f, 55.0f, 14.0f, 1.0f, 100.0f,  0.0f } },
    { "Lo-Fi Beats",    { 50.0f, 25.0f, 45.0f, 4500.0f,  18.0f, 30.0f, 10.0f, 2.0f, 100.0f, -1.0f } },
    { "Broken Radio",   { 70.0f, 55.0f, 65.0f, 2800.0f,  35.0f, 40.0f, 8.0f,  3.0f, 100.0f, -2.0f } },
    { "Warm Reel",      { 18.0f, 10.0f, 65.0f, 9000.0f,  8.0f,  0.0f,  16.0f, 1.0f, 100.0f, -1.0f } },
    { "Crushed Dreams", { 40.0f, 30.0f, 55.0f, 6000.0f,  15.0f, 15.0f, 6.0f,  6.0f, 100.0f, -2.0f } },
    { "Telephone",      { 8.0f,  8.0f,  30.0f, 2600.0f,  20.0f, 8.0f,  9.0f,  3.0f, 100.0f,  1.0f } },
    { "Eclipse Total",  { 85.0f, 65.0f, 80.0f, 3800.0f,  45.0f, 55.0f, 7.0f,  4.0f, 100.0f, -3.0f } },
    { "Dream Tape",     { 65.0f, 20.0f, 30.0f, 8000.0f,  12.0f, 5.0f,  14.0f, 1.0f, 100.0f,  0.0f } },
};
} // namespace

//==============================================================================
// Editor: eclipse que late con el audio y dos carretes que giran con la cinta
//==============================================================================
class EclipseEditor : public GalaxyEditor
{
public:
    explicit EclipseEditor (EclipseProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 5, 820, 640),
          proc (p),
          meterIn (&p.meters.in, theme, "IN"),
          meterOut (&p.meters.out, theme, "OUT")
    {
        levelSource = &p.meters.out;

        const char* names[] = { "WOW", "FLUTTER", "DRIVE", "TONE", "HISS", "CRACKLE", "BITS", "RATE", "MIX", "OUTPUT" };
        for (int i = 0; i < EclipseProcessor::kNumParams; ++i)
            addKnob (kIds[i], names[i]);

        presetBox.setLookAndFeel (&laf);
        presetBox.addItemList (EclipseProcessor::getPresetNames(), 1);
        presetBox.setSelectedItemIndex (p.getCurrentProgram(), juce::dontSendNotification);
        presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
        addAndMakeVisible (presetBox);

        for (auto* b : { &prevBtn, &nextBtn, &stopBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }
        prevBtn.onClick = [this] { step (-1); };
        nextBtn.onClick = [this] { step (1); };
        stopBtn.onStateChange = [this]
        {
            if (auto* prm = proc.apvts.getParameter ("tapestop"))
                prm->setValueNotifyingHost (stopBtn.isDown() ? 1.0f : 0.0f);
        };

        addAndMakeVisible (meterIn);
        addAndMakeVisible (meterOut);
        resized();
    }

    ~EclipseEditor() override
    {
        stopAnimation();
        presetBox.setLookAndFeel (nullptr);
        for (auto* b : { &prevBtn, &nextBtn, &stopBtn })
            b->setLookAndFeel (nullptr);
    }

    void resized() override
    {
        GalaxyEditor::resized();
        const int w = getWidth();
        prevBtn.setBounds (w - 300, 14, 28, 28);
        presetBox.setBounds (w - 266, 14, 200, 28);
        nextBtn.setBounds (w - 60, 14, 28, 28);
        meterIn.setBounds (w - 300, 52, 150, 12);
        meterOut.setBounds (w - 300, 68, 150, 12);
        stopBtn.setBounds (w / 2 - 170, 298, 340, 40);
    }

protected:
    juce::Rectangle<int> getKnobArea() const override
    {
        auto a = getLocalBounds().reduced (16, 0);
        a.removeFromTop (352);
        a.removeFromBottom (12);
        return a;
    }

    void tick() override
    {
        meterIn.tick();
        meterOut.tick();
        const float sp = proc.tapeSpeed.load();
        angle += 0.07f * sp;
        repaint (0, 80, getWidth(), 220);
    }

    void drawStatic (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawBackdrop (g, w, h, theme, false, 4242, 170);
        drawKnobPanel (g);

        const float ex = w * 0.5f, ey = 190.0f, er = 62.0f;

        // cinta entre los carretes
        const float lx = w * 0.16f, rx = w * 0.84f, ry = 196.0f, rr = 58.0f;
        juce::Path tape;
        tape.startNewSubPath (lx, ry + rr * 0.6f);
        tape.quadraticTo ((lx + rx) * 0.5f, ry + 150.0f, rx, ry + rr * 0.6f);
        g.setColour (juce::Colour (0xff3a1d0c));
        g.strokePath (tape, juce::PathStrokeType (6.0f));
        g.setColour (theme.main.withAlpha (0.5f));
        g.strokePath (tape, juce::PathStrokeType (1.2f));

        // eclipse
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.65f), ex, ey, theme.main.withAlpha (0.0f), ex + 190.0f, ey, true));
        g.fillEllipse (ex - 190.0f, ey - 190.0f, 380.0f, 380.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f), ex, ey, theme.light.withAlpha (0.0f), ex + er * 1.5f, ey, true));
        g.fillEllipse (ex - er * 1.5f, ey - er * 1.5f, er * 3.0f, er * 3.0f);
        g.setColour (juce::Colours::black);
        g.fillEllipse (ex - er, ey - er, er * 2.0f, er * 2.0f);
        g.setColour (theme.light.withAlpha (0.9f));
        g.drawEllipse (ex - er, ey - er, er * 2.0f, er * 2.0f, 2.0f);
    }

    void drawLive (juce::Graphics& g) override
    {
        drawLiveSky (g);

        const float w = (float) getWidth();
        const float ex = w * 0.5f, ey = 190.0f, er = 62.0f;
        const float lv = juce::jlimit (0.0f, 1.0f, level * 3.0f);

        // rayos de la corona: se alargan con el volumen
        for (int i = 0; i < 28; ++i)
        {
            const float a = (float) i * astral::kTwoPi / 28.0f + animPhase * 0.15f;
            const float len = ((i % 2 == 0) ? 30.0f : 18.0f) + lv * 34.0f * (0.5f + 0.5f * std::sin (animPhase * 6.0f + (float) i));
            g.setColour (theme.light.withAlpha (0.30f + 0.4f * lv));
            g.drawLine (ex + std::cos (a) * (er + 6.0f), ey + std::sin (a) * (er + 6.0f),
                        ex + std::cos (a) * (er + 6.0f + len), ey + std::sin (a) * (er + 6.0f + len), 1.5f);
        }

        const float lx = w * 0.16f, rx = w * 0.84f, ry = 196.0f, rr = 58.0f;
        drawReel (g, lx, ry, rr, angle);
        drawReel (g, rx, ry, rr, -angle * 1.15f);

        if (proc.tapeSpeed.load() < 0.97f)
        {
            g.setFont (makeFont (13.0f, juce::Font::bold));
            g.setColour (juce::Colour (0xffff5577));
            g.drawText ("TAPE STOP", (int) ex - 80, (int) ey + 78, 160, 18, juce::Justification::centred);
        }
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xffff8a1f);
        t.light    = juce::Colour (0xffffd58a);
        t.deep1    = juce::Colour (0xff120600);
        t.deep2    = juce::Colour (0xff3a1200);
        t.title    = "ECLIPSE";
        t.subtitle = "LO-FI TAPE, CASSETTE & VINYL  -  ASTRAL EDITION";
        return t;
    }

    void step (int d)
    {
        const int n = EclipseProcessor::kNumPresets;
        const int idx = (presetBox.getSelectedItemIndex() + d + n) % n;
        presetBox.setSelectedItemIndex (idx, juce::sendNotification);
    }

    void drawReel (juce::Graphics& g, float cx, float cy, float r, float ang)
    {
        g.setGradientFill (juce::ColourGradient (theme.deep2.brighter (0.4f), cx - r * 0.5f, cy - r * 0.5f, theme.deep1, cx + r, cy + r, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (theme.main.withAlpha (0.85f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 2.5f);
        g.setColour (theme.light.withAlpha (0.35f));
        g.drawEllipse (cx - r * 0.62f, cy - r * 0.62f, r * 1.24f, r * 1.24f, 1.2f);
        g.setColour (juce::Colour (0xff2a1408).withAlpha (0.9f));
        g.fillEllipse (cx - r * 0.55f, cy - r * 0.55f, r * 1.1f, r * 1.1f);

        for (int i = 0; i < 6; ++i)
        {
            const float a = ang + (float) i * astral::kTwoPi / 6.0f;
            g.setColour (theme.light.withAlpha (0.85f));
            g.drawLine (cx + std::cos (a) * r * 0.16f, cy + std::sin (a) * r * 0.16f,
                        cx + std::cos (a) * r * 0.50f, cy + std::sin (a) * r * 0.50f, 3.0f);
        }
        g.setColour (theme.main);
        g.fillEllipse (cx - r * 0.14f, cy - r * 0.14f, r * 0.28f, r * 0.28f);
    }

    EclipseProcessor& proc;
    LevelMeter meterIn, meterOut;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, stopBtn { "TAPE STOP  (manten presionado)" };
    float angle = 0.0f;
};

//==============================================================================
// Procesador
//==============================================================================
EclipseProcessor::EclipseProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout EclipseProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("wow",     "Wow",     0.0f,   100.0f,   10.0f,    " %"));
    layout.add (makeFloat ("flutter", "Flutter", 0.0f,   100.0f,   8.0f,     " %"));
    layout.add (makeFloat ("drive",   "Drive",   0.0f,   100.0f,   25.0f,    " %"));
    layout.add (makeFloat ("tone",    "Tone",    800.0f, 20000.0f, 12000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("noise",   "Hiss",    0.0f,   100.0f,   6.0f,     " %"));
    layout.add (makeFloat ("crackle", "Crackle", 0.0f,   100.0f,   0.0f,     " %"));
    layout.add (makeFloat ("bits",    "Bits",    4.0f,   16.0f,    16.0f,    " bit"));
    layout.add (makeFloat ("rate",    "Rate",    1.0f,   16.0f,    1.0f,     "x"));
    layout.add (makeFloat ("mix",     "Mix",     0.0f,   100.0f,   100.0f,   " %"));
    layout.add (makeFloat ("output",  "Output",  -18.0f, 6.0f,     0.0f,     " dB", 1));
    layout.add (makeBool  ("tapestop", "Tape Stop", false));
    return layout;
}

juce::StringArray EclipseProcessor::getPresetNames()
{
    juce::StringArray names;
    for (auto& p : kPresets)
        names.add (p.name);
    return names;
}

const juce::String EclipseProcessor::getProgramName (int index)
{
    if (index >= 0 && index < kNumPresets)
        return kPresets[index].name;
    return {};
}

void EclipseProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, kNumPresets - 1, index);
    currentPreset = index;
    for (int i = 0; i < kNumParams; ++i)
        if (auto* prm = apvts.getParameter (kIds[i]))
        {
            const auto r = prm->getNormalisableRange();
            const float v = juce::jlimit (r.start, r.end, kPresets[index].v[i]);
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        }
}

void EclipseProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (int c = 0; c < 2; ++c)
    {
        dl[(size_t) c].prepare ((int) (1.6 * sr));
        lp[(size_t) c].reset();
        hp[(size_t) c].reset();
        bump[(size_t) c].reset();
        hiss[(size_t) c].reset();
    }
    wowPhase = wowPhase2 = flutPhase = flutPhase2 = walk = 0.0f;
    crk = 0.0f;
    speed = 1.0f;
    dCur = (float) (0.012 * sr);
    holdCount = 0;
    held[0] = held[1] = 0.0f;
    setLatencySamples ((int) (0.012 * sr));
}

bool EclipseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void EclipseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    meters.pushIn (buffer);

    if (buffer.getNumChannels() < 2 || dl[0].size < 16)
        return;

    using namespace astral;
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float wow     = get ("wow") * 0.01f;
    const float flutter = get ("flutter") * 0.01f;
    const float drive   = get ("drive") * 0.01f;
    const float toneHz  = get ("tone");
    const float noise   = get ("noise") * 0.01f;
    const float crackle = get ("crackle") * 0.01f;
    const float bits    = get ("bits");
    const int   rateN   = juce::jmax (1, (int) get ("rate"));
    const float mix     = get ("mix") * 0.01f;
    const float outG    = dbToGain (get ("output"));
    const bool  stopHeld = get ("tapestop") > 0.5f;

    const float sr = (float) sampleRate;
    const float baseDelay = 0.012f * sr;
    const float maxLag = 0.9f * sr;
    const float wowDepth = wow * 0.008f * sr;
    const float flutDepth = flutter * 0.0008f * sr;
    const float wowInc = kTwoPi * 0.7f / sr, wowInc2 = kTwoPi * 0.23f / sr;
    const float flutInc = kTwoPi * 8.3f / sr, flutInc2 = kTwoPi * 13.7f / sr;

    const float satG = 1.0f + drive * 12.0f;
    const float satComp = 1.0f / std::pow (satG, 0.75f);
    const bool crushOn = bits < 15.5f || rateN > 1;
    const float levels = std::pow (2.0f, bits - 1.0f);
    const float hissAmp = noise * 0.05f;
    const float crkProb = crackle * crackle * 0.0010f;
    const float dustProb = crackle * 0.006f;
    const float stopStep = 1.0f / (0.9f * sr);
    const float spinStep = 1.0f / (0.2f * sr);

    for (int c = 0; c < 2; ++c)
    {
        lp[(size_t) c].lowpass (sampleRate, toneHz, 0.707f);
        hp[(size_t) c].highpass (sampleRate, 35.0f, 0.707f);
        bump[(size_t) c].lowShelf (sampleRate, 90.0f, 1.0f + drive * 3.0f);
        hiss[(size_t) c].highpass (sampleRate, 3500.0f, 0.707f);
    }

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        // ---- TAPE STOP: la cinta frena, y al soltar gira rapido hasta alcanzar el audio en vivo
        if (stopHeld)
            speed = juce::jmax (0.0f, speed - stopStep);
        else if (dCur > baseDelay + 1.0f)
            speed = juce::jmin (1.8f, speed + spinStep);
        else
            speed = juce::jmin (1.0f, speed + spinStep);

        dCur += 1.0f - speed;
        if (! stopHeld && dCur <= baseDelay)
        {
            dCur = baseDelay;
            if (speed > 1.0f)
                speed = 1.0f;
        }
        dCur = juce::jlimit (baseDelay, baseDelay + maxLag, dCur);
        const float sp = juce::jlimit (0.0f, 1.0f, speed);
        const float tapeGain = speed >= 1.0f ? 1.0f : std::pow (sp, 0.5f);
        const float mixEff = mix + (1.0f - mix) * (1.0f - sp);

        // ---- modulacion de la velocidad de la cinta
        wowPhase += wowInc;     if (wowPhase > kTwoPi) wowPhase -= kTwoPi;
        wowPhase2 += wowInc2;   if (wowPhase2 > kTwoPi) wowPhase2 -= kTwoPi;
        flutPhase += flutInc;   if (flutPhase > kTwoPi) flutPhase -= kTwoPi;
        flutPhase2 += flutInc2; if (flutPhase2 > kTwoPi) flutPhase2 -= kTwoPi;
        walk += (rng.nextFloat() - 0.5f) * 0.002f;
        walk *= 0.9995f;

        const float mod = wowDepth * (0.7f * std::sin (wowPhase) + 0.3f * std::sin (wowPhase2))
                          + flutDepth * (std::sin (flutPhase) + 0.5f * std::sin (flutPhase2) + 40.0f * walk);
        const float readPos = juce::jmax (2.0f, dCur + mod);

        // ---- chasquidos de vinilo (compartidos entre canales)
        if (crackle > 0.001f)
        {
            if (rng.nextFloat() < crkProb)
                crk = (rng.nextBool() ? 1.0f : -1.0f) * (0.3f + 0.7f * rng.nextFloat());
            else if (rng.nextFloat() < dustProb)
                crk = (rng.nextFloat() * 2.0f - 1.0f) * 0.08f;
        }
        const float crackNow = crk;
        crk *= 0.9f;

        bool doHold = false;
        if (crushOn)
        {
            if (holdCount <= 0)
            {
                doHold = true;
                holdCount = rateN;
            }
            --holdCount;
        }

        for (int c = 0; c < 2; ++c)
        {
            const float in = ch[c][i];
            dl[(size_t) c].push (in);

            const float dry = dl[(size_t) c].read (baseDelay);
            float wet = dl[(size_t) c].read (readPos) * tapeGain;

            // saturacion de cinta
            if (drive > 0.001f)
                wet = std::tanh (wet * satG) * satComp;
            wet = bump[(size_t) c].process (wet);
            wet = hp[(size_t) c].process (wet);

            // bits y frecuencia de muestreo
            if (crushOn)
            {
                if (doHold)
                    held[c] = std::round (wet * levels) / levels;
                wet = held[c];
            }

            wet = lp[(size_t) c].process (wet);

            // siseo de cinta y chasquidos
            if (noise > 0.001f)
                wet += hiss[(size_t) c].process (rng.nextFloat() * 2.0f - 1.0f) * hissAmp * tapeGain;
            wet += crackNow * (c == 0 ? 1.0f : 0.8f);

            ch[c][i] = (dry * (1.0f - mixEff) + wet * mixEff) * outG;
        }
    }

    tapeSpeed.store (juce::jlimit (0.0f, 1.0f, speed));
    meters.pushOut (buffer);
}

juce::AudioProcessorEditor* EclipseProcessor::createEditor()
{
    return new EclipseEditor (*this);
}

void EclipseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void EclipseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EclipseProcessor();
}
#endif
