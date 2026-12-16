#include "VoMix.h"
#include "Assistant.h"
#include "Analyzer.h"

using namespace galaxy;

//==============================================================================
// Analizador de espectro en vivo
//==============================================================================
class SpectrumView : public juce::Component
{
public:
    SpectrumView (VoMixProcessor& p, const Theme& t) : proc (p), theme (t), fft (11)
    {
        for (int i = 0; i < kN; ++i)
            window[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) (kN - 1));
        bands.fill (0.0f);
        peaks.fill (0.0f);
        data.fill (0.0f);
    }

    void tick()
    {
        const int w = proc.getScopeWrite();
        for (int i = 0; i < kN; ++i)
            data[(size_t) i] = proc.getScopeSample (w - kN + i) * window[(size_t) i];
        for (int i = kN; i < kN * 2; ++i)
            data[(size_t) i] = 0.0f;

        fft.performFrequencyOnlyForwardTransform (data.data());

        double sr = proc.getSampleRate();
        if (sr < 8000.0)
            sr = 44100.0;

        for (int b = 0; b < kBands; ++b)
        {
            const double f0 = 40.0 * std::pow (18000.0 / 40.0, (double) b / (double) kBands);
            const double f1 = 40.0 * std::pow (18000.0 / 40.0, (double) (b + 1) / (double) kBands);
            const int k0 = juce::jmax (1, (int) (f0 * kN / sr));
            const int k1 = juce::jmin (kN / 2 - 1, juce::jmax (k0 + 1, (int) (f1 * kN / sr)));
            float m = 0.0f;
            for (int k = k0; k <= k1; ++k)
                m = juce::jmax (m, data[(size_t) k]);
            const float db = 20.0f * std::log10 (m / 512.0f + 1.0e-6f);
            const float norm = juce::jlimit (0.0f, 1.0f, (db + 78.0f) / 78.0f);
            bands[(size_t) b] = juce::jmax (norm, bands[(size_t) b] * 0.86f);
            peaks[(size_t) b] = juce::jmax (bands[(size_t) b], peaks[(size_t) b] - 0.012f);
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        drawGlassPanel (g, r.reduced (1.0f), theme, 14.0f);

        const auto area = r.reduced (14.0f, 10.0f).withTrimmedBottom (12.0f);
        const float bw = area.getWidth() / (float) kBands;

        for (int b = 0; b < kBands; ++b)
        {
            const float h = juce::jmax (1.5f, bands[(size_t) b] * area.getHeight());
            const float x = area.getX() + (float) b * bw;
            g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.85f), 0.0f, area.getBottom(),
                                                     theme.light, 0.0f, area.getBottom() - area.getHeight(), false));
            g.fillRoundedRectangle (x + 1.0f, area.getBottom() - h, bw - 2.0f, h, 1.5f);
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.fillRect (x + 1.0f, area.getBottom() - peaks[(size_t) b] * area.getHeight() - 2.0f, bw - 2.0f, 1.5f);
        }

        g.setFont (makeFont (10.0f));
        g.setColour (theme.light.withAlpha (0.6f));
        const char* labels[] = { "100", "1k", "10k" };
        const double freqs[] = { 100.0, 1000.0, 10000.0 };
        for (int i = 0; i < 3; ++i)
        {
            const float pos = (float) (std::log (freqs[i] / 40.0) / std::log (18000.0 / 40.0));
            g.drawText (labels[i], (int) (area.getX() + pos * area.getWidth()) - 14, (int) r.getBottom() - 14, 28, 12, juce::Justification::centred, false);
        }
    }

private:
    static constexpr int kN = 2048;
    static constexpr int kBands = 64;

    VoMixProcessor& proc;
    Theme theme;
    juce::dsp::FFT fft;
    std::array<float, kN * 2> data;
    std::array<float, kN> window;
    std::array<float, kBands> bands, peaks;
};

//==============================================================================
// Lista de estilos / artistas
//==============================================================================
class StyleListModel : public juce::ListBoxModel
{
public:
    explicit StyleListModel (const Theme& t) : theme (t) {}

    int getNumRows() override { return (int) vomix::styles().size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row < 0 || row >= getNumRows())
            return;

        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (3.0f, 2.0f);
        g.setColour (selected ? theme.main.withAlpha (0.55f) : juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (selected ? theme.light : theme.main.withAlpha (0.25f));
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (selected ? 1.0f : 0.88f));
        g.setFont (makeFont (13.0f, selected ? juce::Font::bold : juce::Font::plain));
        g.drawText (vomix::styles()[(size_t) row].name, r.reduced (12.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, true);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        if (onPick)
            onPick (row);
    }

    std::function<void (int)> onPick;

private:
    Theme theme;
};

//==============================================================================
// Editor
//==============================================================================
class VoMixEditor : public GalaxyEditor,
                    public juce::FileDragAndDropTarget
{
public:
    explicit VoMixEditor (VoMixProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 9, 1000, 720),
          proc (p),
          styleModel (theme),
          meterIn (&p.meters.in, theme, "IN"),
          meterOut (&p.meters.out, theme, "OUT"),
          spectrum (p, theme)
    {
        levelSource = &p.meters.out;

        struct KDef { const char* id; const char* name; };
        struct GDef { const char* name; int row; const char* led; std::vector<KDef> k; };
        const std::vector<GDef> defs = {
            { "TUNE",       0, nullptr,   { { "tune", "AMOUNT" }, { "key", "KEY" }, { "scale", "SCALE" } } },
            { "EQ",         0, "eq_on",   { { "hpf", "HPF" }, { "low", "LOW" }, { "mud", "MUD" }, { "pres", "PRESENCE" }, { "air", "AIR" } } },
            { "DE-ESS",     1, "ess_on",  { { "deess", "AMOUNT" } } },
            { "COMPRESSOR", 1, "comp_on", { { "thresh", "THRESH" }, { "ratio", "RATIO" }, { "attack", "ATTACK" }, { "release", "RELEASE" }, { "makeup", "MAKEUP" } } },
            { "SATURATION", 1, "sat_on",  { { "drive", "DRIVE" } } },
            { "DOUBLER",    2, "dbl_on",  { { "dbl", "AMOUNT" } } },
            { "DELAY",      2, "dly_on",  { { "dtime", "TIME" }, { "dfeed", "FEEDBACK" }, { "dmix", "MIX" } } },
            { "REVERB",     2, "rev_on",  { { "rsize", "SIZE" }, { "rpre", "PRE-DLY" }, { "rmix", "MIX" } } },
            { "OUTPUT",     2, nullptr,   { { "output", "OUTPUT" }, { "mix", "DRY/WET" } } },
        };

        for (auto& gd : defs)
        {
            Group grp;
            grp.name = gd.name;
            grp.row = gd.row;
            for (auto& kd : gd.k)
            {
                auto& kh = addKnob (kd.id, kd.name);
                grp.knobs.push_back (&kh);
            }
            if (gd.led != nullptr)
            {
                auto led = std::make_unique<LedButton> (theme);
                addAndMakeVisible (*led);
                ledAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, gd.led, *led));
                grp.led = led.get();
                leds.push_back (std::move (led));
            }
            groups.push_back (std::move (grp));
        }

        // estilos / artistas
        styleList.setModel (&styleModel);
        styleList.setRowHeight (30);
        styleList.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        styleList.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        styleModel.onPick = [this] (int row)
        {
            vomix::applyStyle (state, row);
            setReply (juce::String::fromUTF8 ("Estilo ") + juce::String (vomix::styles()[(size_t) row].name)
                      + juce::String::fromUTF8 (" cargado (aproximación). Mira cómo se movieron las perillas; ajusta con las etiquetas o escríbeme."));
        };
        addAndMakeVisible (styleList);

        // chat
        input.setLookAndFeel (&laf);
        input.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Pídeme lo que quieras: \"hazme sonar como Junior H\", \"más aire\", \"autotune re menor\"..."),
                                      theme.light.withAlpha (0.5f));
        input.setFont (makeFont (14.0f));
        input.onReturnKey = [this] { runCommand (input.getText()); input.clear(); };
        addAndMakeVisible (input);

        for (auto* b : { &sendBtn, &refBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }
        sendBtn.onClick = [this] { runCommand (input.getText()); input.clear(); };
        refBtn.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> (juce::String::fromUTF8 ("Elige una canción o voz de referencia"), juce::File(),
                                                           "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
            juce::Component::SafePointer<VoMixEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->analyseAndApply (fc.getResult());
                                  });
        };

        abBtn.setLookAndFeel (&laf);
        addAndMakeVisible (abBtn);
        abAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "bypass", abBtn);

        struct Chip { const char* label; const char* phrase; };
        const Chip chipDefs[] = { { "Más aire", "más aire" }, { "Más cuerpo", "más graves" }, { "Menos sibilancia", "sibilancia" },
                                  { "Más presencia", "más presencia" }, { "Más compresión", "más compresión" }, { "Más ancho", "más ancha" },
                                  { "Más reverb", "más reverb" }, { "Autotune", "autotune" }, { "Reset", "reset" } };
        for (auto& c : chipDefs)
        {
            auto b = std::make_unique<juce::TextButton> (juce::String::fromUTF8 (c.label));
            b->setLookAndFeel (&laf);
            const juce::String phrase = juce::String::fromUTF8 (c.phrase);
            b->onClick = [this, phrase] { runCommand (phrase); };
            addAndMakeVisible (*b);
            chips.push_back (std::move (b));
        }

        replyLabel.setFont (makeFont (13.5f));
        replyLabel.setColour (juce::Label::textColourId, theme.light);
        replyLabel.setJustificationType (juce::Justification::topLeft);
        setReply (juce::String::fromUTF8 ("Hola, soy VO-MIX. Elige un estilo a la izquierda, toca una etiqueta, escríbeme, o suelta aquí una canción "
                                          "de referencia (\"steal a mix\"). Activa A/B BYPASS para comparar con el sonido original."));
        addAndMakeVisible (replyLabel);

        addAndMakeVisible (meterIn);
        addAndMakeVisible (meterOut);
        addAndMakeVisible (spectrum);

        resized();
    }

    ~VoMixEditor() override
    {
        stopAnimation();
        input.setLookAndFeel (nullptr);
        abBtn.setLookAndFeel (nullptr);
        for (auto* b : { &sendBtn, &refBtn })
            b->setLookAndFeel (nullptr);
        for (auto& c : chips)
            c->setLookAndFeel (nullptr);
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
        dragOver = false;
        if (files.size() > 0)
            analyseAndApply (juce::File (files[0]));
        repaint (chatBounds());
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint (chatBounds()); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint (chatBounds()); }

    void resized() override
    {
        GalaxyEditor::resized();
        panels.clear();

        const int cell = 78, rowH = 128, top = 218, gapX = 6;
        int x = 214, y = top, currentRow = -1;

        for (auto& grp : groups)
        {
            if (grp.row != currentRow)
            {
                currentRow = grp.row;
                x = 214;
                y = top + grp.row * rowH;
            }

            const int n = (int) grp.knobs.size();
            const int pw = n * cell + 10;
            panels.push_back ({ grp.name, juce::Rectangle<int> (x, y, pw, rowH - 6) });

            for (int k = 0; k < n; ++k)
            {
                auto* kh = grp.knobs[(size_t) k];
                kh->label.setBounds (x + 5 + k * cell, y + 22, cell, 14);
                kh->slider.setBounds (x + 5 + k * cell, y + 36, cell, rowH - 6 - 36 - 4);
            }
            if (grp.led != nullptr)
                grp.led->setBounds (x + pw - 24, y + 4, 18, 18);

            x += pw + gapX;
        }

        const int w = getWidth();
        input.setBounds (84, 92, 530, 30);
        sendBtn.setBounds (622, 92, 90, 30);
        refBtn.setBounds (720, 92, 120, 30);
        abBtn.setBounds (850, 92, 126, 30);

        int cx = 84;
        for (auto& c : chips)
        {
            c->setBounds (cx, 130, 96, 26);
            cx += 100;
        }
        replyLabel.setBounds (84, 162, 880, 44);

        styleList.setBounds (20, 246, 182, 348);
        spectrum.setBounds (16, 608, w - 32, 100);
        meterIn.setBounds (w - 330, 18, 150, 14);
        meterOut.setBounds (w - 330, 38, 150, 14);
    }

protected:
    void tick() override
    {
        meterIn.tick();
        meterOut.tick();
        spectrum.tick();
        repaint (orbBounds());
    }

    void drawStatic (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawBackdrop (g, w, h, theme, false);
        drawPlanet (g, w - 72.0f, 40.0f, 18.0f, theme);

        drawGlassPanel (g, chatBounds().toFloat(), theme, 16.0f);

        const juce::Rectangle<float> sl (16.0f, 218.0f, 190.0f, 380.0f);
        drawGlassPanel (g, sl, theme, 12.0f);
        g.setColour (theme.light);
        g.setFont (makeFont (11.5f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("ESTILOS / ARTISTAS"), (int) sl.getX() + 14, (int) sl.getY() + 6, 160, 16, juce::Justification::centredLeft);

        for (auto& pnl : panels)
        {
            const auto r = pnl.second.toFloat();
            drawGlassPanel (g, r, theme, 12.0f);
            g.setColour (theme.light);
            g.setFont (makeFont (11.5f, juce::Font::bold));
            g.drawText (pnl.first, (int) r.getX() + 12, (int) r.getY() + 5, (int) r.getWidth() - 40, 16, juce::Justification::centredLeft);
        }
    }

    void drawLive (juce::Graphics& g) override
    {
        drawLiveSky (g);

        // orbe del asistente: late y se mueve con el audio
        const auto ob = orbBounds().toFloat();
        const float ox = ob.getCentreX(), oy = ob.getCentreY();
        const float pulse = 0.5f + 0.5f * std::sin (animPhase * 3.0f);
        const float lv = juce::jlimit (0.0f, 1.0f, level * 3.0f);
        const float rad = 19.0f + 3.0f * pulse + 5.0f * lv;
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.55f), ox, oy, theme.main.withAlpha (0.0f), ox + rad * 2.0f, oy, true));
        g.fillEllipse (ox - rad * 2.0f, oy - rad * 2.0f, rad * 4.0f, rad * 4.0f);
        g.setGradientFill (juce::ColourGradient (theme.light, ox - 8.0f, oy - 10.0f, theme.deep2, ox + 18.0f, oy + 20.0f, true));
        g.fillEllipse (ox - rad, oy - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (theme.light.withAlpha (0.8f));
        g.drawEllipse (ox - rad - 5.0f, oy - rad - 5.0f, (rad + 5.0f) * 2.0f, (rad + 5.0f) * 2.0f, 1.2f);
        for (int i = 0; i < 5; ++i)
        {
            const float bh = 5.0f + (8.0f + 14.0f * lv) * (0.5f + 0.5f * std::sin (animPhase * 7.0f + (float) i * 1.3f));
            g.setColour (juce::Colours::white.withAlpha (0.92f));
            g.fillRoundedRectangle (ox - 11.0f + (float) i * 5.0f, oy - bh * 0.5f, 3.0f, bh, 1.5f);
        }
    }

private:
    struct Group
    {
        juce::String name;
        int row = 0;
        LedButton* led = nullptr;
        std::vector<KnobHolder*> knobs;
    };

    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xffff4fa3);
        t.light    = juce::Colour (0xffffb3d9);
        t.deep1    = juce::Colour (0xff14031a);
        t.deep2    = juce::Colour (0xff3d0b3f);
        t.title    = "VO-MIX";
        t.subtitle = "VOCAL CHAIN ASSISTANT  -  ASTRAL EDITION";
        return t;
    }

    juce::Rectangle<int> chatBounds() const { return { 16, 84, getWidth() - 32, 126 }; }
    juce::Rectangle<int> orbBounds() const { return { 24, 96, 56, 56 }; }

    void setReply (const juce::String& text) { replyLabel.setText (text, juce::dontSendNotification); }

    void runCommand (const juce::String& raw)
    {
        const auto text = raw.trim();
        if (text.isEmpty())
            return;
        setReply (vomix::runAssistant (state, text));
    }

    void analyseAndApply (const juce::File& f)
    {
        const auto r = vomix::analyseFile (f);
        if (! r.ok)
        {
            setReply (juce::String::fromUTF8 ("No pude leer ese archivo. Prueba con WAV, MP3, FLAC o AIFF de más de unos segundos."));
            return;
        }

        static const char* const names[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
        vomix::setVal (state, "low", r.low);
        vomix::setVal (state, "mud", r.mud);
        vomix::setVal (state, "pres", r.pres);
        vomix::setVal (state, "air", r.air);
        vomix::setVal (state, "key", (float) r.key);
        vomix::setVal (state, "scale", r.minor ? 2.0f : 1.0f);
        if (vomix::getVal (state, "tune") < 40.0f)
            vomix::setVal (state, "tune", 55.0f);

        setReply (juce::String::fromUTF8 ("Referencia analizada: tonalidad ") + names[r.key] + (r.minor ? " menor" : " mayor")
                  + juce::String::fromUTF8 (". Ajusté el EQ (graves ") + juce::String (r.low, 1) + ", lodo " + juce::String (r.mud, 1)
                  + ", presencia " + juce::String (r.pres, 1) + ", aire " + juce::String (r.air, 1)
                  + juce::String::fromUTF8 (" dB) y activé el autotune en esa tonalidad. Es una aproximación, afínalo a tu gusto."));
    }

    VoMixProcessor& proc;
    StyleListModel styleModel;
    LevelMeter meterIn, meterOut;
    SpectrumView spectrum;
    std::vector<Group> groups;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> panels;
    std::vector<std::unique_ptr<LedButton>> leds;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> ledAtt;
    std::vector<std::unique_ptr<juce::TextButton>> chips;
    juce::ListBox styleList { "styles", nullptr };
    juce::TextEditor input;
    juce::TextButton sendBtn { "HABLAR" }, refBtn { "REFERENCIA" };
    juce::ToggleButton abBtn { "A/B  BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> abAtt;
    juce::Label replyLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragOver = false;
};

//==============================================================================
// Procesador
//==============================================================================
VoMixProcessor::VoMixProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VoMixProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("tune", "Tune", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeChoice ("key", "Key", juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (makeChoice ("scale", "Scale", juce::StringArray { "Chrom", "Major", "Minor" }, 0));
    layout.add (makeFloat ("hpf", "HPF", 20.0f, 400.0f, 100.0f, " Hz", 0, 0.5f));
    layout.add (makeFloat ("low", "Low", -12.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("mud", "Mud", -12.0f, 6.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("pres", "Presence", -6.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("air", "Air", -6.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("deess", "De-Ess", 0.0f, 100.0f, 30.0f, " %"));
    layout.add (makeFloat ("thresh", "Threshold", -40.0f, 0.0f, -18.0f, " dB", 1));
    layout.add (makeFloat ("ratio", "Ratio", 1.0f, 10.0f, 3.0f, ":1", 1));
    layout.add (makeFloat ("attack", "Attack", 1.0f, 60.0f, 10.0f, " ms", 1));
    layout.add (makeFloat ("release", "Release", 20.0f, 500.0f, 120.0f, " ms"));
    layout.add (makeFloat ("makeup", "Makeup", 0.0f, 15.0f, 3.0f, " dB", 1));
    layout.add (makeFloat ("drive", "Drive", 0.0f, 100.0f, 10.0f, " %"));
    layout.add (makeFloat ("dbl", "Doubler", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeChoice ("dtime", "Delay Time", juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "Slap" }, 1));
    layout.add (makeFloat ("dfeed", "Feedback", 0.0f, 90.0f, 25.0f, " %"));
    layout.add (makeFloat ("dmix", "Delay Mix", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeFloat ("rsize", "Size", 0.0f, 100.0f, 35.0f, " %"));
    layout.add (makeFloat ("rpre", "Pre-Delay", 0.0f, 120.0f, 15.0f, " ms"));
    layout.add (makeFloat ("rmix", "Reverb Mix", 0.0f, 100.0f, 10.0f, " %"));
    layout.add (makeFloat ("output", "Output", -24.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("mix", "Dry/Wet", 0.0f, 100.0f, 100.0f, " %"));
    layout.add (makeBool ("eq_on", "EQ On", true));
    layout.add (makeBool ("ess_on", "De-Ess On", true));
    layout.add (makeBool ("comp_on", "Comp On", true));
    layout.add (makeBool ("sat_on", "Sat On", true));
    layout.add (makeBool ("dbl_on", "Doubler On", true));
    layout.add (makeBool ("dly_on", "Delay On", true));
    layout.add (makeBool ("rev_on", "Reverb On", true));
    layout.add (makeBool ("bypass", "Bypass", false));
    return layout;
}

void VoMixProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    detector.prepare (sr);
    for (int c = 0; c < 2; ++c)
    {
        shifter[(size_t) c].prepare ((int) (0.05 * sr));
        dly[(size_t) c].prepare ((int) (2.1 * sr));
        hpf[(size_t) c].reset();
        low[(size_t) c].reset();
        mud[(size_t) c].reset();
        pres[(size_t) c].reset();
        air[(size_t) c].reset();
        ess[(size_t) c].reset();
    }
    dblLine.prepare ((int) (0.1 * sr));
    preLine.prepare ((int) (0.25 * sr));
    reverb.setSampleRate (sr);
    reverb.reset();

    ratioSm = ratioTarget = 1.0f;
    env = 0.0f;
    essEnv[0] = essEnv[1] = 0.0f;
    dfLpL = dfLpR = 0.0f;
    dSm = (float) (0.25 * sr);
    lfoA = lfoB = 0.0f;
}

bool VoMixProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void VoMixProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    meters.pushIn (buffer);

    if (buffer.getNumChannels() < 2 || dly[0].size < 16)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    using namespace astral;

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
    const int n = buffer.getNumSamples();

    auto pushScope = [this, &ch, n]()
    {
        int w = scopeW.load();
        for (int i = 0; i < n; ++i)
            scope[(size_t) ((w + i) & 2047)] = 0.5f * (ch[0][i] + ch[1][i]);
        scopeW.store (w + n);
    };

    if (get ("bypass") > 0.5f)
    {
        pushScope();
        meters.pushOut (buffer);
        gainReduction.store (0.0f);
        return;
    }

    const float tune    = get ("tune") * 0.01f;
    const int   key     = (int) get ("key");
    const int   scaleT  = (int) get ("scale");
    const float hpfHz   = get ("hpf");
    const float lowDb   = get ("low");
    const float mudDb   = get ("mud");
    const float presDb  = get ("pres");
    const float airDb   = get ("air");
    const float deess   = get ("deess") * 0.01f;
    const float thresh  = get ("thresh");
    const float ratio   = juce::jmax (1.0f, get ("ratio"));
    const float atk     = msCoef (get ("attack"), sampleRate);
    const float rel     = msCoef (get ("release"), sampleRate);
    const float makeup  = get ("makeup");
    const float drive   = get ("drive") * 0.01f;
    const float dbl     = get ("dbl") * 0.01f;
    const int   dtimeI  = (int) get ("dtime");
    const float dfeed   = get ("dfeed") * 0.01f;
    const float dmix    = get ("dmix") * 0.01f;
    const float rsize   = get ("rsize") * 0.01f;
    const float rpre    = get ("rpre");
    const float rmix    = get ("rmix") * 0.01f;
    const float outG    = dbToGain (get ("output"));
    const float mix     = get ("mix") * 0.01f;

    const bool eqOn   = get ("eq_on") > 0.5f;
    const bool essOn  = get ("ess_on") > 0.5f;
    const bool compOn = get ("comp_on") > 0.5f;
    const bool satOn  = get ("sat_on") > 0.5f;
    const bool dblOn  = get ("dbl_on") > 0.5f;
    const bool dlyOn  = get ("dly_on") > 0.5f;
    const bool revOn  = get ("rev_on") > 0.5f;

    // tempo del DAW (si no hay, 120 BPM)
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
        {
            if (auto b = info->getBpm())
                bpm = *b;
        }
    }
    bpm = juce::jlimit (30.0, 300.0, bpm);

    static const double beatsTable[4] = { 1.0, 0.5, 1.0 / 3.0, 0.25 };
    float delayTarget = (dtimeI >= 0 && dtimeI < 4)
                            ? (float) (beatsTable[dtimeI] * 60.0 / bpm * sampleRate)
                            : (float) (0.09 * sampleRate);
    delayTarget = juce::jlimit (16.0f, (float) (1.9 * sampleRate), delayTarget);

    for (int c = 0; c < 2; ++c)
    {
        hpf[(size_t) c].highpass (sampleRate, hpfHz, 0.707f);
        low[(size_t) c].lowShelf (sampleRate, 110.0f, lowDb);
        mud[(size_t) c].peak (sampleRate, 320.0f, mudDb, 1.0f);
        pres[(size_t) c].peak (sampleRate, 3500.0f, presDb, 0.9f);
        air[(size_t) c].highShelf (sampleRate, 11000.0f, airDb);
        ess[(size_t) c].highpass (sampleRate, 5500.0f, 0.707f);
    }

    juce::Reverb::Parameters rp;
    rp.roomSize = rsize;
    rp.damping = 0.5f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const bool tuneOn = tune > 0.005f;
    const float winS = (float) (0.025 * sampleRate);
    const float tuneCoef = msCoef (60.0f - 55.0f * tune, sampleRate);
    const float satG = 1.0f + drive * 6.0f;
    const float satComp = 1.0f / std::sqrt (satG);
    const float satAmt = juce::jmin (1.0f, drive * 3.0f);
    const float preSamples = rpre * 0.001f * (float) sampleRate;
    const float lfoIncA = kTwoPi * 0.35f / (float) sampleRate;
    const float lfoIncB = kTwoPi * 0.27f / (float) sampleRate;
    const float dlyAmt = dlyOn ? dmix : 0.0f;
    const float revAmt = revOn ? rmix : 0.0f;
    float grMax = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float in[2] = { ch[0][i], ch[1][i] };
        float x[2] = { in[0], in[1] };

        // ---- afinacion
        if (tuneOn)
        {
            if (detector.push (0.5f * (in[0] + in[1])))
            {
                const float f = detector.getFrequency();
                if (f > 0.0f)
                {
                    const float m = hzToMidi (f);
                    const float snapped = snapToScale (m, key, scaleT);
                    ratioTarget = std::exp2 ((snapped - m) * tune / 12.0f);
                }
                else
                    ratioTarget = 1.0f;
            }
            ratioSm += (ratioTarget - ratioSm) * tuneCoef;
            for (int c = 0; c < 2; ++c)
                x[c] = shifter[(size_t) c].process (x[c], ratioSm, winS);
        }

        // ---- EQ y de-esser
        for (int c = 0; c < 2; ++c)
        {
            float v = x[c];
            if (eqOn)
            {
                v = hpf[(size_t) c].process (v);
                v = low[(size_t) c].process (v);
                v = mud[(size_t) c].process (v);
                v = pres[(size_t) c].process (v);
                v = air[(size_t) c].process (v);
            }
            if (essOn && deess > 0.001f)
            {
                const float s = ess[(size_t) c].process (v);
                const float as = std::abs (s);
                essEnv[c] += (as > essEnv[c] ? 0.2f : 0.004f) * (as - essEnv[c]);
                const float red = juce::jlimit (0.0f, 1.0f, (gainToDb (essEnv[c]) + 38.0f) / 10.0f) * deess;
                v -= s * red * 0.85f;
            }
            x[c] = v;
        }

        // ---- compresor (enlazado)
        if (compOn)
        {
            const float level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
            env += (level > env ? atk : rel) * (level - env);
            const float over = gainToDb (env) - thresh;
            const float grDb = over > 0.0f ? over * (1.0f - 1.0f / ratio) : 0.0f;
            grMax = juce::jmax (grMax, grDb);
            const float gain = dbToGain (makeup - grDb);
            x[0] *= gain;
            x[1] *= gain;
        }

        // ---- saturacion
        if (satOn && drive > 0.001f)
            for (int c = 0; c < 2; ++c)
                x[c] = x[c] * (1.0f - satAmt) + std::tanh (satG * x[c]) * satComp * satAmt;

        // ---- doblaje
        dblLine.push (0.5f * (x[0] + x[1]));
        if (dblOn && dbl > 0.001f)
        {
            lfoA += lfoIncA;
            lfoB += lfoIncB;
            if (lfoA > kTwoPi) lfoA -= kTwoPi;
            if (lfoB > kTwoPi) lfoB -= kTwoPi;
            const float dA = dblLine.read ((float) (0.017 * sampleRate) + std::sin (lfoA) * 0.0012f * (float) sampleRate);
            const float dB = dblLine.read ((float) (0.024 * sampleRate) + std::sin (lfoB) * 0.0015f * (float) sampleRate);
            x[0] += dA * dbl * 0.8f;
            x[1] += dB * dbl * 0.8f;
        }

        // ---- delay estereo (ping-pong)
        const float send = 0.5f * (x[0] + x[1]);
        dSm += (delayTarget - dSm) * 0.0008f;
        const float dOutL = dly[0].read (dSm);
        const float dOutR = dly[1].read (dSm);
        dfLpL += 0.35f * (dOutL - dfLpL);
        dfLpR += 0.35f * (dOutR - dfLpR);
        dly[0].push (send + dfLpR * dfeed);
        dly[1].push (dfLpL * dfeed);

        float wetL = x[0] + dOutL * dlyAmt * 0.7f;
        float wetR = x[1] + dOutR * dlyAmt * 0.7f;

        // ---- reverb
        preLine.push (send + (dOutL + dOutR) * 0.15f * dlyAmt);
        const float rin = preLine.read (preSamples);
        float rl = rin, rr = rin;
        reverb.processStereo (&rl, &rr, 1);
        wetL += rl * revAmt * 0.7f;
        wetR += rr * revAmt * 0.7f;

        ch[0][i] = (in[0] * (1.0f - mix) + wetL * mix) * outG;
        ch[1][i] = (in[1] * (1.0f - mix) + wetR * mix) * outG;
    }

    gainReduction.store (grMax);
    pushScope();
    meters.pushOut (buffer);
}

juce::AudioProcessorEditor* VoMixProcessor::createEditor()
{
    return new VoMixEditor (*this);
}

void VoMixProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VoMixProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoMixProcessor();
}
#endif
