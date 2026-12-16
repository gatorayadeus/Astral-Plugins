#include "ChoirDrop.h"

using namespace galaxy;

//==============================================================================
// Personajes tipo garabato
//==============================================================================
namespace
{
void wobble (juce::Path& p, juce::Point<float> a, juce::Point<float> b, juce::Random& rng, float amp)
{
    p.startNewSubPath (a);
    const int segs = 3;
    for (int i = 1; i < segs; ++i)
    {
        const float t = (float) i / (float) segs;
        p.lineTo (a.x + (b.x - a.x) * t + (rng.nextFloat() - 0.5f) * amp,
                  a.y + (b.y - a.y) * t + (rng.nextFloat() - 0.5f) * amp);
    }
    p.lineTo (b);
}

void drawDoodlePerson (juce::Graphics& g, juce::Point<float> feet, float s, int seed, float mouth, float bounce,
                       juce::Colour ink, juce::Colour robe)
{
    juce::Random rng (seed);
    const float headR = 11.0f * s;
    const float bodyH = 32.0f * s;
    const juce::Point<float> hip (feet.x, feet.y - 22.0f * s + bounce);
    const juce::Point<float> neck (feet.x, hip.y - bodyH);
    const juce::Point<float> headC (neck.x, neck.y - headR - 1.0f * s);
    const float lw = juce::jmax (1.3f, 2.0f * s);
    const juce::PathStrokeType stroke (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // tunica con rayitas
    juce::Path robePath;
    robePath.addTriangle (neck.x, neck.y + 2.0f * s, feet.x - 17.0f * s, feet.y + bounce, feet.x + 17.0f * s, feet.y + bounce);
    g.setColour (robe.withAlpha (0.35f));
    g.fillPath (robePath);

    juce::Path hatch;
    for (int i = -3; i <= 3; ++i)
    {
        const float x0 = feet.x + (float) i * 4.5f * s;
        wobble (hatch, { x0 * 0.7f + neck.x * 0.3f, neck.y + 12.0f * s }, { x0, feet.y - 2.0f * s + bounce }, rng, 1.2f * s);
    }
    g.setColour (robe.withAlpha (0.55f));
    g.strokePath (hatch, juce::PathStrokeType (juce::jmax (0.8f, 1.0f * s)));

    // contorno de la tunica, brazos y piernas
    juce::Path lines;
    wobble (lines, { neck.x, neck.y + 2.0f * s }, { feet.x - 17.0f * s, feet.y + bounce }, rng, 1.5f * s);
    wobble (lines, { neck.x, neck.y + 2.0f * s }, { feet.x + 17.0f * s, feet.y + bounce }, rng, 1.5f * s);
    wobble (lines, { feet.x - 17.0f * s, feet.y + bounce }, { feet.x + 17.0f * s, feet.y + bounce }, rng, 1.5f * s);

    const float armUp = 8.0f + 14.0f * (rng.nextFloat());
    wobble (lines, { neck.x, neck.y + 9.0f * s }, { neck.x - 20.0f * s, neck.y - armUp * s * 0.6f }, rng, 1.5f * s);
    wobble (lines, { neck.x, neck.y + 9.0f * s }, { neck.x + 20.0f * s, neck.y + (rng.nextBool() ? -armUp : 6.0f) * s * 0.6f }, rng, 1.5f * s);
    g.setColour (ink);
    g.strokePath (lines, stroke);

    // cabeza
    juce::Path head;
    const int pts = 18;
    for (int i = 0; i < pts; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) pts;
        const float r = headR + (rng.nextFloat() - 0.5f) * 1.6f * s;
        const float px = headC.x + std::cos (a) * r;
        const float py = headC.y + std::sin (a) * r;
        if (i == 0)
            head.startNewSubPath (px, py);
        else
            head.lineTo (px, py);
    }
    head.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillPath (head);
    g.setColour (ink);
    g.strokePath (head, stroke);

    // pelo (garabatos)
    juce::Path hair;
    for (int i = 0; i < 4; ++i)
    {
        const float hx = headC.x + ((float) i - 1.5f) * 4.0f * s;
        wobble (hair, { hx, headC.y - headR + 1.0f * s }, { hx + (rng.nextFloat() - 0.5f) * 5.0f * s, headC.y - headR - 5.0f * s }, rng, 1.0f * s);
    }
    g.strokePath (hair, juce::PathStrokeType (juce::jmax (0.9f, 1.4f * s)));

    // cara cantando
    g.setColour (ink);
    g.fillEllipse (headC.x - 4.5f * s, headC.y - 3.5f * s, 2.2f * s, 2.2f * s);
    g.fillEllipse (headC.x + 2.3f * s, headC.y - 3.5f * s, 2.2f * s, 2.2f * s);
    const float mh = (1.5f + 7.0f * mouth) * s;
    g.setColour (juce::Colour (0xff04140a));
    g.fillEllipse (headC.x - 2.8f * s, headC.y + 1.5f * s, 5.6f * s, mh);
    g.setColour (ink);
    g.drawEllipse (headC.x - 2.8f * s, headC.y + 1.5f * s, 5.6f * s, mh, 1.0f);

    // notas musicales
    g.setFont (symbolFont (15.0f * s));
    g.setColour (ink.withAlpha (0.35f + 0.55f * mouth));
    g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (rng.nextBool() ? 0x266A : 0x266B)),
                juce::Rectangle<float> (18.0f * s, 18.0f * s).withCentre ({ headC.x + 17.0f * s, headC.y - 14.0f * s }),
                juce::Justification::centred, false);
}
} // namespace

//==============================================================================
// Editor
//==============================================================================
class ChoirDropEditor : public GalaxyEditor, public juce::FileDragAndDropTarget
{
public:
    explicit ChoirDropEditor (ChoirDropProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 8, 900, 640),
          proc (p),
          clipView (theme, "TU VOZ  -  grabada, importada o arrastrada", theme.light)
    {
        levelSource = &p.meters.out;

        const char* ids[]   = { "voices", "spread", "detune", "distance", "shout", "tone", "width", "roar",
                                "echo", "etime", "efeed", "rsize", "rmix", "dry", "choir", "output" };
        const char* names[] = { "CROWD", "SPREAD", "DETUNE", "DISTANCE", "SHOUT", "TONE", "WIDTH", "ROAR",
                                "ECHO", "ECHO TIME", "ECHO FEED", "STADIUM", "STADIUM MIX", "DRY", "CHOIR", "OUTPUT" };
        for (int i = 0; i < 16; ++i)
            addKnob (ids[i], names[i]);

        addAndMakeVisible (clipView);
        clipView.setEmptyText (juce::String::fromUTF8 ("ARRASTRA UNA VOZ AQU\xC3\x8D"),
                               juce::String::fromUTF8 ("o graba con REC (modo CLIP)  \xE2\x80\xA2  o usa LIVE con tu pista"));

        for (auto* b : { &recBtn, &playBtn, &clearBtn, &loadBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }

        sourceBox.setLookAndFeel (&laf);
        sourceBox.addItemList (juce::StringArray { "LIVE", "CLIP" }, 1);
        addAndMakeVisible (sourceBox);
        sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "source", sourceBox);

        loopBtn.setLookAndFeel (&laf);
        addAndMakeVisible (loopBtn);
        loopAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "loop", loopBtn);

        recBtn.onClick = [this]
        {
            if (proc.isRecording())
            {
                proc.stopRecording();
                if (auto* prm = proc.apvts.getParameter ("source"))
                    prm->setValueNotifyingHost (1.0f);
            }
            else
                proc.startRecording();
        };
        playBtn.onClick  = [this] { proc.setPreview (! proc.isPreviewing()); };
        clearBtn.onClick = [this] { proc.clearClip(); };
        loadBtn.onClick  = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Elige una voz", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
            juce::Component::SafePointer<ChoirDropEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->loadFile (fc.getResult());
                                  });
        };

        resized();
        refreshPeaks();
    }

    ~ChoirDropEditor() override
    {
        stopAnimation();
        for (auto* b : { &recBtn, &playBtn, &clearBtn, &loadBtn })
            b->setLookAndFeel (nullptr);
        sourceBox.setLookAndFeel (nullptr);
        loopBtn.setLookAndFeel (nullptr);
    }

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (auto& f : files)
            if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".flac")
                || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".ogg"))
                return true;
        return false;
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        clipView.setHighlight (false);
        if (files.size() > 0)
            loadFile (juce::File (files[0]));
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { clipView.setHighlight (true); }
    void fileDragExit (const juce::StringArray&) override { clipView.setHighlight (false); }

    void resized() override
    {
        GalaxyEditor::resized();
        clipView.setBounds (24, 86, 450, 150);
        recBtn.setBounds (34, 246, 62, 28);
        playBtn.setBounds (102, 246, 62, 28);
        clearBtn.setBounds (170, 246, 62, 28);
        loadBtn.setBounds (238, 246, 70, 28);
        sourceBox.setBounds (318, 246, 78, 28);
        loopBtn.setBounds (402, 246, 70, 28);
    }

protected:
    juce::Rectangle<int> getKnobArea() const override
    {
        auto a = getLocalBounds().reduced (14, 0);
        a.removeFromTop (290);
        a.removeFromBottom (12);
        return a;
    }

    void tick() override
    {
        refreshPeaks();
        clipView.setPlayhead (proc.clipHead.load());
        recBtn.setButtonText (proc.isRecording() ? "STOP" : "REC");
        playBtn.setButtonText (proc.isPreviewing() ? "STOP" : "PLAY");
        if (wasRecording && ! proc.isRecording())
            proc.stopRecording();
        wasRecording = proc.isRecording();
        repaint (choirBounds());
    }

    void drawStatic (juce::Graphics& g) override
    {
        drawBackdrop (g, (float) getWidth(), (float) getHeight(), theme, true);
        drawKnobPanel (g);
        const auto cb = choirBounds();
        drawGlassPanel (g, cb.toFloat(), theme, 16.0f);
        g.setGradientFill (juce::ColourGradient (theme.light.withAlpha (0.22f), (float) cb.getCentreX(), (float) cb.getBottom(),
                                                 theme.light.withAlpha (0.0f), (float) cb.getCentreX(), (float) cb.getY(), true));
        g.fillRoundedRectangle (cb.toFloat(), 16.0f);
    }

    void drawLive (juce::Graphics& g) override
    {
        drawLiveSky (g);

        // multitud de garabatos cantando (se mueven con el volumen)
        const auto cb = choirBounds();
        const float baseY = (float) cb.getBottom() - 8.0f;
        const float cx = (float) cb.getCentreX();
        const float lv = juce::jlimit (0.0f, 1.0f, level * 3.0f);
        struct P { float dx, dy, s; };
        const P people[] = { { -150, -34, 0.78f }, { -50, -40, 0.78f }, { 50, -40, 0.78f }, { 150, -34, 0.78f },
                             { -100, -10, 0.95f }, { 0, -14, 0.95f }, { 100, -10, 0.95f } };
        int idx = 0;
        for (auto& pr : people)
        {
            const float ph = animPhase * 6.0f + (float) idx * 0.9f;
            const float bounce = -lv * 6.0f * std::abs (std::sin (ph));
            const float mouth = juce::jlimit (0.1f, 1.0f, 0.2f + lv * (0.6f + 0.4f * std::sin (ph * 1.7f)));
            drawDoodlePerson (g, { cx + pr.dx, baseY + pr.dy }, pr.s, 100 + idx * 17, mouth, bounce,
                              theme.light, idx % 2 == 0 ? theme.main : juce::Colour (0xff7be8a0));
            ++idx;
        }
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff35d46b);
        t.light    = juce::Colour (0xffb4ffc8);
        t.deep1    = juce::Colour (0xff031a0c);
        t.deep2    = juce::Colour (0xff0b4d24);
        t.title    = "CHOIRDROP";
        t.subtitle = "STADIUM CROWD & CHANT GENERATOR  -  ASTRAL EDITION";
        return t;
    }

    juce::Rectangle<int> choirBounds() const { return { 484, 86, 392, 188 }; }

    void loadFile (const juce::File& f)
    {
        if (proc.loadClipFromFile (f))
            if (auto* prm = proc.apvts.getParameter ("source"))
                prm->setValueNotifyingHost (1.0f);
    }

    void refreshPeaks()
    {
        if (proc.clipVersion.load() != lastVersion)
        {
            lastVersion = proc.clipVersion.load();
            proc.getClipPeaks (peaks, 420);
            if (proc.getClipLength() > 0)
                clipView.setPeaks (peaks);
            else
                clipView.setPeaks ({});
        }
    }

    ChoirDropProcessor& proc;
    WaveformView clipView;
    juce::TextButton recBtn { "REC" }, playBtn { "PLAY" }, clearBtn { "CLEAR" }, loadBtn { "CARGAR" };
    juce::ComboBox sourceBox;
    juce::ToggleButton loopBtn { "LOOP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loopAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<float> peaks;
    int lastVersion = -1;
    bool wasRecording = false;
};

//==============================================================================
// Procesador
//==============================================================================
ChoirDropProcessor::ChoirDropProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ChoirDropProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeInt   ("voices",   "Crowd",       4, 32, 16));
    layout.add (makeFloat ("spread",   "Spread",      10.0f, 150.0f, 60.0f, " ms"));
    layout.add (makeFloat ("detune",   "Detune",      0.0f, 30.0f, 10.0f, " ct"));
    layout.add (makeFloat ("distance", "Distance",    0.0f, 100.0f, 35.0f, " %"));
    layout.add (makeFloat ("shout",    "Shout",       0.0f, 100.0f, 30.0f, " %"));
    layout.add (makeFloat ("tone",     "Tone",        1000.0f, 20000.0f, 9000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("width",    "Width",       0.0f, 100.0f, 85.0f, " %"));
    layout.add (makeFloat ("roar",     "Roar",        0.0f, 100.0f, 15.0f, " %"));
    layout.add (makeFloat ("echo",     "Echo",        0.0f, 100.0f, 25.0f, " %"));
    layout.add (makeFloat ("etime",    "Echo Time",   120.0f, 600.0f, 320.0f, " ms"));
    layout.add (makeFloat ("efeed",    "Echo Feed",   0.0f, 80.0f, 35.0f, " %"));
    layout.add (makeFloat ("rsize",    "Stadium",     0.0f, 100.0f, 85.0f, " %"));
    layout.add (makeFloat ("rmix",     "Stadium Mix", 0.0f, 100.0f, 35.0f, " %"));
    layout.add (makeFloat ("dry",      "Dry",         0.0f, 100.0f, 50.0f, " %"));
    layout.add (makeFloat ("choir",    "Choir",       0.0f, 150.0f, 100.0f, " %"));
    layout.add (makeFloat ("output",   "Output",      -24.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeChoice ("source",  "Source", juce::StringArray { "Live", "Clip" }, 0));
    layout.add (makeBool  ("loop",     "Loop", true));
    return layout;
}

void ChoirDropProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    ring.prepare ((int) (0.6 * sr));
    echoL.prepare ((int) (0.8 * sr));
    echoR.prepare ((int) (0.8 * sr));

    juce::Random seed (4242);
    for (auto& v : voices)
    {
        v.r1 = seed.nextFloat();
        v.r2 = seed.nextFloat();
        v.r3 = seed.nextFloat();
        v.r4 = seed.nextFloat() * 2.0f - 1.0f;
        v.phase = seed.nextFloat() * astral::kTwoPi;
        v.lp = 0.0f;
    }

    reverb.setSampleRate (sr);
    reverb.reset();
    recBuf.assign ((size_t) (30.0 * sr), 0.0f);
    recPos.store (0);
    envFollow = roarLp = echoLpL = echoLpR = crowdLpL = crowdLpR = 0.0f;
    clipPos = 0.0;
    wasPlaying = clipPlaying = false;
}

bool ChoirDropProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ChoirDropProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    meters.pushIn (buffer);

    if (buffer.getNumChannels() < 2 || ring.size < 16)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    using namespace astral;

    const int   nVoices  = juce::jlimit (1, kMaxVoices, (int) get ("voices"));
    const float spreadMs = get ("spread");
    const float detune   = get ("detune");
    const float distance = get ("distance") * 0.01f;
    const float shout    = get ("shout") * 0.01f;
    const float toneHz   = get ("tone");
    const float width    = get ("width") * 0.01f;
    const float roar     = get ("roar") * 0.01f;
    const float echoMix  = get ("echo") * 0.01f;
    const float echoSamp = juce::jlimit (16.0f, (float) (0.75 * sampleRate), get ("etime") * 0.001f * (float) sampleRate);
    const float echoFb   = get ("efeed") * 0.01f;
    const float rsize    = get ("rsize") * 0.01f;
    const float rmix     = get ("rmix") * 0.01f;
    const float dryG     = get ("dry") * 0.01f;
    const float choirG   = get ("choir") * 0.01f;
    const float outG     = dbToGain (get ("output"));
    const bool  clipMode = ((int) get ("source")) == 1;
    const bool  loopClip = get ("loop") > 0.5f;
    const float sr       = (float) sampleRate;

    // ---- estado del DAW y del clip
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
            hostPlaying = info->getIsPlaying();
    }
    const bool wantPlay = hostPlaying || preview.load();
    if (wantPlay && ! wasPlaying)
    {
        clipPos = 0.0;
        clipPlaying = true;
    }
    if (! wantPlay)
        clipPlaying = false;
    wasPlaying = wantPlay;

    juce::SpinLock::ScopedTryLockType clipTry (clipLock);
    const bool haveClip = clipTry.isLocked() && ! clip.empty();
    const int clipSize = haveClip ? (int) clip.size() : 0;

    // ---- parametros de cada voz de la multitud (retardo, "distancia", paneo, desafinacion)
    for (int v = 0; v < nVoices; ++v)
    {
        auto& vo = voices[(size_t) v];
        const float f = 0.3f + 0.9f * vo.r2;
        vo.inc = kTwoPi * f / sr;
        const float depthWanted = detune * sr / (1731.0f * kTwoPi * f);
        vo.depth = juce::jmin (depthWanted, 0.02f * sr);
        vo.base = juce::jmax ((0.004f + spreadMs * 0.001f * std::pow (vo.r1, 1.3f)) * sr, vo.depth + 4.0f);
        const float cutoff = toneHz + (1800.0f - toneHz) * distance * vo.r3;
        vo.coef = 1.0f - std::exp (-kTwoPi * juce::jmax (400.0f, cutoff) / sr);
        vo.gain = 1.0f - 0.55f * distance * vo.r3;
        const float pan = juce::jlimit (-1.0f, 1.0f, vo.r4 * width);
        const float ang = (pan + 1.0f) * kPi * 0.25f;
        vo.gL = std::cos (ang);
        vo.gR = std::sin (ang);
    }

    const float norm = choirG / std::pow ((float) nVoices, 0.65f);
    const float satG = 1.0f + shout * 6.0f;
    const float satAmt = juce::jmin (1.0f, shout * 2.0f);
    const float satComp = 1.0f / std::sqrt (satG);
    const float roarCoef = 1.0f - std::exp (-kTwoPi * 1200.0f / sr);
    const float echoLpCoef = 1.0f - std::exp (-kTwoPi * 2500.0f / sr);
    const float envCoef = msCoef (30.0f, sampleRate);

    juce::Reverb::Parameters rp;
    rp.roomSize = rsize;
    rp.damping = 0.4f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();
    float clipHeadNow = -1.0f;

    for (int i = 0; i < n; ++i)
    {
        const float monoIn = 0.5f * (l[i] + r[i]);

        if (recording.load())
        {
            const int rpos = recPos.load();
            if (rpos < (int) recBuf.size())
            {
                recBuf[(size_t) rpos] = monoIn;
                recPos.store (rpos + 1);
            }
            else
                recording.store (false);
        }

        // ---- fuente: pista en vivo o clip
        float src = monoIn;
        if (clipMode)
        {
            src = 0.0f;
            if (haveClip && clipPlaying)
            {
                const int ci = (int) clipPos;
                if (ci >= 0 && ci < clipSize)
                    src = clip[(size_t) ci];
                clipPos += 1.0;
                if (clipPos >= (double) clipSize)
                {
                    if (loopClip)
                        clipPos = 0.0;
                    else
                    {
                        clipPlaying = false;
                        preview.store (false);
                    }
                }
            }
        }
        ring.push (src);

        envFollow += envCoef * (std::abs (src) - envFollow);

        // ---- la multitud: copias retrasadas, filtradas por "distancia" y con micro-modulacion
        float cL = 0.0f, cR = 0.0f;
        for (int v = 0; v < nVoices; ++v)
        {
            auto& vo = voices[(size_t) v];
            vo.phase += vo.inc;
            if (vo.phase > kTwoPi)
                vo.phase -= kTwoPi;
            const float x = ring.read (vo.base + vo.depth * std::sin (vo.phase));
            vo.lp += vo.coef * (x - vo.lp);
            const float y = vo.lp * vo.gain;
            cL += y * vo.gL;
            cR += y * vo.gR;
        }
        cL *= norm;
        cR *= norm;

        // rugido de la multitud (ruido que aparece cuando hay voz)
        if (roar > 0.001f)
        {
            const float nz = rng.nextFloat() * 2.0f - 1.0f;
            roarLp += roarCoef * (nz - roarLp);
            const float rv = roarLp * roar * 0.9f * juce::jmin (1.0f, envFollow * 6.0f);
            cL += rv;
            cR += rv * 0.9f;
        }

        // gritos: saturacion suave de toda la multitud
        if (satAmt > 0.001f)
        {
            cL = cL * (1.0f - satAmt) + std::tanh (satG * cL) * satComp * satAmt;
            cR = cR * (1.0f - satAmt) + std::tanh (satG * cR) * satComp * satAmt;
        }

        // eco de las gradas (ping-pong)
        const float eL = echoL.read (echoSamp);
        const float eR = echoR.read (echoSamp);
        echoLpL += echoLpCoef * (eL - echoLpL);
        echoLpR += echoLpCoef * (eR - echoLpR);
        const float eIn = 0.5f * (cL + cR);
        echoL.push (eIn + echoLpR * echoFb);
        echoR.push (echoLpL * echoFb);

        // estadio
        float rl = 0.5f * (cL + cR + eL * echoMix + eR * echoMix);
        float rr = rl;
        reverb.processStereo (&rl, &rr, 1);

        const float outL = (src * dryG + cL + eL * echoMix + rl * rmix) * outG;
        const float outR = (src * dryG + cR + eR * echoMix + rr * rmix) * outG;
        l[i] = outL;
        r[i] = outR;

        if (haveClip && clipPlaying && clipSize > 0)
            clipHeadNow = (float) (clipPos / (double) clipSize);
    }

    clipHead.store (clipHeadNow);
    meters.pushOut (buffer);
}

//==============================================================================
bool ChoirDropProcessor::loadClipFromFile (const juce::File& file)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 16)
        return false;

    const int n = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60.0));
    const int chans = (int) juce::jmin (2u, reader->numChannels);

    juce::AudioBuffer<float> tmp (chans, n);
    reader->read (&tmp, 0, n, 0, true, true);

    std::vector<float> mono ((size_t) n, 0.0f);
    for (int c = 0; c < chans; ++c)
    {
        const float* src = tmp.getReadPointer (c);
        for (int i = 0; i < n; ++i)
            mono[(size_t) i] += src[i] / (float) chans;
    }
    loadClipFromBuffer (std::move (mono), reader->sampleRate);
    return true;
}

void ChoirDropProcessor::loadClipFromBuffer (std::vector<float> mono, double fileSr)
{
    if (mono.size() < 16 || fileSr < 8000.0)
        return;

    const double ratio = fileSr / sampleRate;
    const int outLen = juce::jmax (16, (int) ((double) mono.size() / ratio));
    std::vector<float> out ((size_t) outLen, 0.0f);
    for (int i = 0; i < outLen; ++i)
    {
        const double p = (double) i * ratio;
        const size_t i0 = juce::jmin (mono.size() - 1, (size_t) p);
        const size_t i1 = juce::jmin (mono.size() - 1, i0 + 1);
        const float fr = (float) (p - (double) i0);
        out[(size_t) i] = mono[i0] * (1.0f - fr) + mono[i1] * fr;
    }

    {
        juce::SpinLock::ScopedLockType sl (clipLock);
        clip = std::move (out);
        clipLength.store ((int) clip.size());
    }
    clipVersion.fetch_add (1);
}

void ChoirDropProcessor::clearClip()
{
    preview.store (false);
    {
        juce::SpinLock::ScopedLockType sl (clipLock);
        clip.clear();
        clipLength.store (0);
    }
    clipVersion.fetch_add (1);
}

void ChoirDropProcessor::startRecording()
{
    recPos.store (0);
    recording.store (true);
}

void ChoirDropProcessor::stopRecording()
{
    recording.store (false);
    const int n = juce::jmin (recPos.load(), (int) recBuf.size());
    if (n > 16)
    {
        {
            juce::SpinLock::ScopedLockType sl (clipLock);
            clip.assign (recBuf.begin(), recBuf.begin() + n);
            clipLength.store (n);
        }
        recPos.store (0);
        clipVersion.fetch_add (1);
    }
}

void ChoirDropProcessor::getClipPeaks (std::vector<float>& peaks, int bins)
{
    peaks.assign ((size_t) bins, 0.0f);
    juce::SpinLock::ScopedLockType sl (clipLock);
    const int n = (int) clip.size();
    if (n <= 0)
        return;

    for (int b = 0; b < bins; ++b)
    {
        const int s0 = (int) ((juce::int64) n * b / bins);
        const int s1 = juce::jmax (s0 + 1, (int) ((juce::int64) n * (b + 1) / bins));
        float m = 0.0f;
        for (int i = s0; i < s1 && i < n; ++i)
            m = juce::jmax (m, std::abs (clip[(size_t) i]));
        peaks[(size_t) b] = m;
    }
}

juce::AudioProcessorEditor* ChoirDropProcessor::createEditor()
{
    return new ChoirDropEditor (*this);
}

void ChoirDropProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ChoirDropProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChoirDropProcessor();
}
#endif
