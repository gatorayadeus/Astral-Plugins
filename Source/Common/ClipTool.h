#pragma once

// Base compartida por BACKVERB y STUTTERVOX:
//  - el audio se graba desde el DAW, se importa o se arrastra a la interfaz
//  - el plugin NO suena por si solo en un insert: solo pasa el audio tal cual
//  - al cargar audio se genera el efecto sobre la primera silaba (forma de onda abajo)
//  - el efecto se puede escuchar, exportar a WAV, arrastrar al DAW, o sonar sincronizado antes de la voz

#include "Galaxy.h"
#include "Dsp.h"
#include <atomic>
#include <functional>
#include <vector>

namespace cliptool
{
inline std::vector<float> resampleLinear (const std::vector<float>& in, double srcSr, double dstSr)
{
    if (in.empty() || std::abs (srcSr - dstSr) < 0.5)
        return in;

    const double ratio = srcSr / dstSr;
    const size_t outLen = (size_t) juce::jmax (1.0, (double) in.size() / ratio);
    std::vector<float> out (outLen, 0.0f);
    for (size_t i = 0; i < outLen; ++i)
    {
        const double p = (double) i * ratio;
        const size_t i0 = juce::jmin (in.size() - 1, (size_t) p);
        const size_t i1 = juce::jmin (in.size() - 1, i0 + 1);
        const float fr = (float) (p - (double) i0);
        out[i] = in[i0] * (1.0f - fr) + in[i1] * fr;
    }
    return out;
}

// Busca el inicio de la primera silaba y su duracion aproximada
inline void analyseClip (const std::vector<float>& x, double sr, int& onset, int& syllLen)
{
    const int win = juce::jmax (1, (int) (0.005 * sr));
    const int nWin = (int) x.size() / win;
    onset = 0;
    syllLen = (int) (0.3 * sr);
    if (nWin < 4)
        return;

    std::vector<float> env ((size_t) nWin, 0.0f);
    float peak = 0.0f;
    for (int w = 0; w < nWin; ++w)
    {
        float sum = 0.0f;
        for (int i = 0; i < win; ++i)
        {
            const float v = x[(size_t) (w * win + i)];
            sum += v * v;
        }
        env[(size_t) w] = std::sqrt (sum / (float) win);
        peak = juce::jmax (peak, env[(size_t) w]);
    }
    if (peak < 1.0e-4f)
        return;

    const float thr = peak * 0.12f;
    int ow = 0;
    while (ow < nWin && env[(size_t) ow] < thr)
        ++ow;
    if (ow >= nWin)
        ow = 0;
    onset = juce::jmax (0, ow * win - (int) (0.010 * sr));

    const int searchEnd = juce::jmin (nWin, ow + (int) (0.4 * sr / (double) win));
    float localPeak = 0.0f;
    int peakIdx = ow;
    for (int w = ow; w < searchEnd; ++w)
        if (env[(size_t) w] > localPeak)
        {
            localPeak = env[(size_t) w];
            peakIdx = w;
        }

    int ew = peakIdx;
    const int maxWin = (int) (0.8 * sr / (double) win);
    while (ew < nWin && env[(size_t) ew] >= 0.35f * localPeak && (ew - ow) < maxWin)
        ++ew;

    syllLen = juce::jlimit ((int) (0.12 * sr), (int) (0.9 * sr), (ew - ow) * win + (int) (0.02 * sr));
}
} // namespace cliptool

//==============================================================================
class ClipToolProcessor : public juce::AudioProcessor,
                          private juce::AudioProcessorValueTreeState::Listener
{
public:
    struct Rendered { std::vector<float> l, r; };

    static void addCommonParams (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
    {
        using namespace galaxy;
        layout.add (makeFloat ("syllable", "Syllable", 60.0f, 1500.0f, 300.0f, " ms"));
        layout.add (makeFloat ("gap", "Gap", 0.0f, 300.0f, 0.0f, " ms"));
        layout.add (makeFloat ("level", "Level", -24.0f, 12.0f, 0.0f, " dB", 1));
        layout.add (makeFloat ("start", "Start", 0.0f, 600.0f, 0.0f, " s", 2));
        layout.add (makeBool ("monitor", "Monitor Vocal", false));
    }

    explicit ClipToolProcessor (juce::AudioProcessorValueTreeState::ParameterLayout layout)
        : AudioProcessor (BusesProperties()
                              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "STATE", std::move (layout))
    {
        for (auto* p : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                apvts.addParameterListener (rp->paramID, this);
    }

    ~ClipToolProcessor() override
    {
        for (auto* p : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                apvts.removeParameterListener (rp->paramID, this);
    }

    //==============================================================================
    void prepareToPlay (double sr, int) override
    {
        if (std::abs (sr - clipSR) > 0.5)
        {
            juce::SpinLock::ScopedLockType sl (lock);
            if (! clip.empty())
            {
                clip = cliptool::resampleLinear (clip, clipSR, sr);
                onset = (int) std::lround ((double) onset * sr / clipSR);
                clipLen.store ((int) clip.size());
                onsetAtomic.store (onset);
            }
            clipSR = sr;
        }
        sampleRate = sr;
        recBuf.assign ((size_t) (30.0 * sr), 0.0f);
        recPos.store (0);
        previewPos = 0;
        dirty.store (true);
    }

    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
            && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        meters.pushIn (buffer);
        const int n = buffer.getNumSamples();

        if (buffer.getNumChannels() < 2)
        {
            meters.pushOut (buffer);
            return;
        }

        bool playing = false, haveHost = false;
        juce::int64 hostSample = 0;
        if (auto* ph = getPlayHead())
        {
            if (auto pos = ph->getPosition())
            {
                playing = pos->getIsPlaying();
                if (auto t = pos->getTimeInSamples())
                {
                    hostSample = *t;
                    haveHost = true;
                }
            }
        }

        float* l = buffer.getWritePointer (0);
        float* r = buffer.getWritePointer (1);

        // ---- grabacion desde el DAW (el audio sigue pasando intacto)
        if (recording.load())
        {
            if (recStartSample.load() < 0)
                recStartSample.store (haveHost ? hostSample : 0);

            int rp = recPos.load();
            for (int i = 0; i < n; ++i)
            {
                if (rp >= (int) recBuf.size())
                {
                    recording.store (false);
                    break;
                }
                recBuf[(size_t) rp++] = 0.5f * (l[i] + r[i]);
            }
            recPos.store (rp);
        }

        if (previewRestart.exchange (false))
            previewPos = 0;

        const int pmode = previewMode.load();
        float clipHeadNow = -1.0f, fxHeadNow = -1.0f;

        juce::SpinLock::ScopedTryLockType tl (lock);
        if (tl.isLocked())
        {
            const int rLen = (int) rendL.size();
            const int cLen = (int) clip.size();

            if (cLen > 0 && rLen > 0 && (playing || pmode != 0))
            {
                const double sr = sampleRate;
                const float lvl = astral::dbToGain (getParam ("level"));
                const juce::int64 clipStart = (juce::int64) std::llround ((double) getParam ("start") * sr);
                const juce::int64 gap = (juce::int64) std::llround ((double) getParam ("gap") * 0.001 * sr);
                const juce::int64 T = clipStart + (juce::int64) onset - gap - (juce::int64) rLen;
                const bool monitor = getParam ("monitor") > 0.5f;

                // sincronizado con el DAW: el efecto termina justo donde empieza la primera silaba
                if (playing && haveHost)
                {
                    for (int i = 0; i < n; ++i)
                    {
                        const juce::int64 t = hostSample + i - T;
                        if (t >= 0 && t < rLen)
                        {
                            l[i] += rendL[(size_t) t] * lvl;
                            r[i] += rendR[(size_t) t] * lvl;
                        }
                        if (monitor)
                        {
                            const juce::int64 ci = hostSample + i - clipStart;
                            if (ci >= 0 && ci < cLen)
                            {
                                l[i] += clip[(size_t) ci];
                                r[i] += clip[(size_t) ci];
                            }
                        }
                    }
                    const juce::int64 tEnd = hostSample + n - T;
                    if (tEnd >= 0 && tEnd < rLen)
                        fxHeadNow = (float) tEnd / (float) rLen;
                    const juce::int64 cEnd = hostSample + n - clipStart;
                    if (cEnd >= 0 && cEnd < cLen)
                        clipHeadNow = (float) cEnd / (float) cLen;
                }

                // escucha manual desde la interfaz (efecto, o efecto + voz)
                if (pmode != 0)
                {
                    juce::int64 p = previewPos;
                    const juce::int64 vocalStart = (juce::int64) rLen + gap - (juce::int64) onset;
                    const juce::int64 endAt = pmode == 2 ? juce::jmax ((juce::int64) rLen, vocalStart + cLen) : (juce::int64) rLen;

                    for (int i = 0; i < n; ++i)
                    {
                        if (p >= endAt)
                        {
                            previewMode.store (0);
                            break;
                        }
                        if (p < rLen)
                        {
                            l[i] += rendL[(size_t) p] * lvl;
                            r[i] += rendR[(size_t) p] * lvl;
                        }
                        if (pmode == 2)
                        {
                            const juce::int64 ci = p - vocalStart;
                            if (ci >= 0 && ci < cLen)
                            {
                                l[i] += clip[(size_t) ci];
                                r[i] += clip[(size_t) ci];
                            }
                        }
                        ++p;
                    }
                    previewPos = p;
                    if (p < rLen)
                        fxHeadNow = (float) p / (float) rLen;
                    if (pmode == 2)
                    {
                        const juce::int64 ci = p - vocalStart;
                        if (ci >= 0 && ci < cLen)
                            clipHeadNow = (float) ci / (float) cLen;
                    }
                }
            }
        }

        clipHead.store (clipHeadNow);
        fxHead.store (fxHeadNow);
        meters.pushOut (buffer);
    }

    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    // Estado: ademas de los parametros se guarda el audio cargado
    void getStateInformation (juce::MemoryBlock& dest) override
    {
        auto xml = apvts.copyState().createXml();
        if (xml == nullptr)
            return;

        std::vector<float> c;
        int on = 0;
        {
            juce::SpinLock::ScopedLockType sl (lock);
            c = clip;
            on = onset;
        }
        if (! c.empty() && (double) c.size() < sampleRate * 61.0)
        {
            std::vector<juce::int16> pcm (c.size());
            for (size_t i = 0; i < c.size(); ++i)
                pcm[i] = (juce::int16) juce::jlimit (-32767, 32767, (int) std::lround (c[i] * 32767.0f));
            xml->setAttribute ("clipB64", juce::Base64::toBase64 (pcm.data(), pcm.size() * sizeof (juce::int16)));
            xml->setAttribute ("clipSR", sampleRate);
            xml->setAttribute ("clipOnset", on);
        }
        copyXmlToBinary (*xml, dest);
    }

    void setStateInformation (const void* data, int size) override
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
            return;

        const juce::String b64 = xml->getStringAttribute ("clipB64");
        const double csr = xml->getDoubleAttribute ("clipSR", 44100.0);
        const int con = xml->getIntAttribute ("clipOnset", 0);
        xml->removeAttribute ("clipB64");
        apvts.replaceState (juce::ValueTree::fromXml (*xml));

        if (b64.isNotEmpty())
        {
            juce::MemoryOutputStream mo;
            if (juce::Base64::convertFromBase64 (mo, b64))
            {
                const auto* pcm = static_cast<const juce::int16*> (mo.getData());
                const size_t cnt = mo.getDataSize() / sizeof (juce::int16);
                std::vector<float> mono (cnt);
                for (size_t i = 0; i < cnt; ++i)
                    mono[i] = (float) pcm[i] / 32767.0f;
                loadBuffer (std::move (mono), csr, false, con);
            }
        }
    }

    //==============================================================================
    // API para la interfaz (hilo de mensajes)
    bool loadFile (const juce::File& file)
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples < 256)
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

        setParamReal ("start", 0.0f);
        loadBuffer (std::move (mono), reader->sampleRate, true, 0);
        return true;
    }

    void loadBuffer (std::vector<float> mono, double fileSr, bool analyse = true, int savedOnset = 0)
    {
        if (mono.size() < 256 || fileSr < 8000.0)
            return;

        previewMode.store (0);
        std::vector<float> res = cliptool::resampleLinear (mono, fileSr, sampleRate);
        float pk = 0.0f;
        for (float v : res)
            pk = juce::jmax (pk, std::abs (v));

        int on = 0, sy = (int) (0.3 * sampleRate);
        if (analyse)
            cliptool::analyseClip (res, sampleRate, on, sy);
        else
            on = juce::jlimit (0, (int) res.size() - 1, (int) std::lround ((double) savedOnset * sampleRate / fileSr));

        {
            juce::SpinLock::ScopedLockType sl (lock);
            clip = std::move (res);
            clipSR = sampleRate;
            onset = on;
            clipPeak = pk;
            clipLen.store ((int) clip.size());
            onsetAtomic.store (on);
        }

        if (analyse)
            setParamReal ("syllable", (float) sy * 1000.0f / (float) sampleRate);

        clipVersion.fetch_add (1);
        renderNow();
    }

    void clearClip()
    {
        previewMode.store (0);
        {
            juce::SpinLock::ScopedLockType sl (lock);
            clip.clear();
            rendL.clear();
            rendR.clear();
            clipLen.store (0);
            onsetAtomic.store (0);
            effectLen.store (0);
        }
        clipVersion.fetch_add (1);
        effectVersion.fetch_add (1);
    }

    void startRecording()
    {
        recPos.store (0);
        recStartSample.store (-1);
        recording.store (true);
    }

    void stopRecording()
    {
        recording.store (false);
        const int n = juce::jmin (recPos.load(), (int) recBuf.size());
        if (n > 256)
        {
            std::vector<float> mono (recBuf.begin(), recBuf.begin() + n);
            const juce::int64 st = recStartSample.load();
            recPos.store (0);
            loadBuffer (std::move (mono), sampleRate, true, 0);
            if (st >= 0)
                setParamReal ("start", (float) ((double) st / sampleRate));
        }
    }

    bool isRecording() const { return recording.load(); }

    // 0 = parar, 1 = solo efecto, 2 = efecto + voz
    void setPreview (int mode)
    {
        previewRestart.store (true);
        previewMode.store (mode);
    }
    int getPreview() const { return previewMode.load(); }

    void renderIfNeeded()
    {
        if (dirty.exchange (false))
            renderNow();
    }

    void renderNow()
    {
        std::vector<float> seg;
        float pk = 1.0f;
        {
            juce::SpinLock::ScopedLockType sl (lock);
            if (clip.empty())
                return;
            const int need = juce::jmax (64, (int) (segmentMs() * 0.001 * sampleRate));
            const int from = juce::jlimit (0, (int) clip.size() - 1, onset);
            const int to = juce::jmin ((int) clip.size(), from + need);
            seg.assign (clip.begin() + from, clip.begin() + to);
            pk = clipPeak;
        }

        Rendered out = renderEffect (seg, pk, sampleRate);
        if (out.l.size() != out.r.size())
            out.r.resize (out.l.size(), 0.0f);

        {
            juce::SpinLock::ScopedLockType sl (lock);
            rendL = std::move (out.l);
            rendR = std::move (out.r);
            effectLen.store ((int) rendL.size());
        }
        effectVersion.fetch_add (1);
    }

    bool exportEffect (const juce::File& file)
    {
        std::vector<float> l, r;
        {
            juce::SpinLock::ScopedLockType sl (lock);
            l = rendL;
            r = rendR;
        }
        if (l.empty())
            return false;

        juce::AudioBuffer<float> buf (2, (int) l.size());
        buf.copyFrom (0, 0, l.data(), (int) l.size());
        buf.copyFrom (1, 0, r.data(), (int) l.size());
        buf.applyGain (astral::dbToGain (getParam ("level")));

        file.deleteFile();
        std::unique_ptr<juce::FileOutputStream> fos (file.createOutputStream());
        if (fos == nullptr)
            return false;

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (fos.get(), sampleRate, 2, 24, juce::StringPairArray(), 0));
        if (writer == nullptr)
            return false;
        fos.release();
        return writer->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    }

    void getClipPeaks (std::vector<float>& out, int bins)
    {
        juce::SpinLock::ScopedLockType sl (lock);
        computePeaks (clip, nullptr, bins, out);
    }

    void getEffectPeaks (std::vector<float>& out, int bins)
    {
        juce::SpinLock::ScopedLockType sl (lock);
        computePeaks (rendL, &rendR, bins, out);
    }

    int getClipLength() const { return clipLen.load(); }
    int getOnset() const { return onsetAtomic.load(); }
    int getEffectLength() const { return effectLen.load(); }
    double getEngineSampleRate() const { return sampleRate; }

    void setParamReal (const char* id, float real)
    {
        if (auto* p = apvts.getParameter (id))
        {
            const auto r = p->getNormalisableRange();
            p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (r.start, r.end, real)));
        }
    }

    float getParam (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState apvts;
    galaxy::Meters meters;
    std::atomic<int> clipVersion { 0 }, effectVersion { 0 };
    std::atomic<float> clipHead { -1.0f }, fxHead { -1.0f };

protected:
    // Genera el efecto (hilo de mensajes). "segment" empieza en la primera silaba.
    virtual Rendered renderEffect (const std::vector<float>& segment, float peakLevel, double sr) = 0;
    virtual float segmentMs() const { return getParam ("syllable"); }

private:
    void parameterChanged (const juce::String& id, float) override
    {
        if (id != "level" && id != "start" && id != "monitor")
            dirty.store (true);
    }

    static void computePeaks (const std::vector<float>& a, const std::vector<float>* b, int bins, std::vector<float>& out)
    {
        out.assign ((size_t) bins, 0.0f);
        const int n = (int) a.size();
        if (n <= 0)
            return;
        for (int k = 0; k < bins; ++k)
        {
            const int s0 = (int) ((juce::int64) n * k / bins);
            const int s1 = juce::jmax (s0 + 1, (int) ((juce::int64) n * (k + 1) / bins));
            float m = 0.0f;
            for (int i = s0; i < s1 && i < n; ++i)
            {
                m = juce::jmax (m, std::abs (a[(size_t) i]));
                if (b != nullptr && (size_t) i < b->size())
                    m = juce::jmax (m, std::abs ((*b)[(size_t) i]));
            }
            out[(size_t) k] = m;
        }
    }

    double sampleRate = 44100.0, clipSR = 44100.0;
    juce::SpinLock lock;
    std::vector<float> clip, rendL, rendR;
    int onset = 0;
    float clipPeak = 1.0f;
    std::atomic<int> clipLen { 0 }, onsetAtomic { 0 }, effectLen { 0 };

    std::vector<float> recBuf;
    std::atomic<int> recPos { 0 };
    std::atomic<juce::int64> recStartSample { -1 };
    std::atomic<bool> recording { false }, dirty { false }, previewRestart { false };
    std::atomic<int> previewMode { 0 };
    juce::int64 previewPos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipToolProcessor)
};

//==============================================================================
// Interfaz comun: audio arriba, efecto generado abajo, botones y perillas
class ClipToolEditor : public galaxy::GalaxyEditor,
                       public juce::FileDragAndDropTarget
{
public:
    struct KnobDef { const char* id; const char* label; };

    ClipToolEditor (ClipToolProcessor& p, galaxy::Theme t, const juce::String& fxTitle, const juce::String& exportFileName,
                    int numColumns, const std::vector<KnobDef>& defs)
        : GalaxyEditor (p, p.apvts, std::move (t), numColumns, 980, 720),
          proc (p),
          clipView (theme, "AUDIO ORIGINAL", theme.light),
          fxView (theme, fxTitle, theme.main.brighter (0.4f)),
          meterIn (&p.meters.in, theme, "IN"),
          meterOut (&p.meters.out, theme, "OUT"),
          exportName (exportFileName)
    {
        levelSource = &p.meters.out;

        for (auto& d : defs)
            addKnob (d.id, d.label);

        addAndMakeVisible (clipView);
        addAndMakeVisible (fxView);
        addAndMakeVisible (meterIn);
        addAndMakeVisible (meterOut);

        clipView.setEmptyText (juce::String::fromUTF8 ("ARRASTRA TU AUDIO AQU\xC3\x8D"),
                               juce::String::fromUTF8 ("o pulsa REC y reproduce la voz en tu DAW  \xE2\x80\xA2  o usa IMPORTAR"));
        fxView.setEmptyText (juce::String::fromUTF8 ("EL EFECTO APARECE AQU\xC3\x8D"),
                             juce::String::fromUTF8 ("se genera solo con la primera s\xC3\xADlaba del audio que cargues"));
        fxView.setHint (juce::String::fromUTF8 ("arrastra esta onda a una pista de tu DAW"));
        fxView.onDragOut = [this] { dragOutEffect(); };

        for (auto* b : { &recBtn, &importBtn, &clearBtn, &fxBtn, &allBtn, &exportBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }

        monitorBtn.setLookAndFeel (&laf);
        addAndMakeVisible (monitorBtn);
        monitorAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "monitor", monitorBtn);

        infoLabel.setFont (galaxy::makeFont (12.0f));
        infoLabel.setColour (juce::Label::textColourId, theme.light.withAlpha (0.85f));
        infoLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (infoLabel);

        recBtn.onClick = [this]
        {
            if (proc.isRecording())
                proc.stopRecording();
            else
                proc.startRecording();
        };
        importBtn.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Elige un audio", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
            juce::Component::SafePointer<ClipToolEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->proc.loadFile (fc.getResult());
                                  });
        };
        clearBtn.onClick = [this] { proc.clearClip(); };
        fxBtn.onClick  = [this] { proc.setPreview (proc.getPreview() == 1 ? 0 : 1); };
        allBtn.onClick = [this] { proc.setPreview (proc.getPreview() == 2 ? 0 : 2); };
        exportBtn.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Guardar el efecto como WAV",
                                                           juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (exportName + ".wav"),
                                                           "*.wav");
            juce::Component::SafePointer<ClipToolEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                      | juce::FileBrowserComponent::warnAboutOverwriting,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult() != juce::File())
                                          safe->proc.exportEffect (fc.getResult().withFileExtension ("wav"));
                                  });
        };

        resized();
        refreshViews();
    }

    ~ClipToolEditor() override
    {
        stopAnimation();
        for (auto* b : { &recBtn, &importBtn, &clearBtn, &fxBtn, &allBtn, &exportBtn })
            b->setLookAndFeel (nullptr);
        monitorBtn.setLookAndFeel (nullptr);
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
            proc.loadFile (juce::File (files[0]));
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { clipView.setHighlight (true); }
    void fileDragExit (const juce::StringArray&) override { clipView.setHighlight (false); }

    void resized() override
    {
        GalaxyEditor::resized();
        const int w = getWidth();
        clipView.setBounds (24, 86, w - 48, 124);
        fxView.setBounds (24, 216, w - 48, 124);

        int x = 24;
        const int y = 348, h = 30, gap = 8;
        auto place = [&] (juce::Component& c, int bw) { c.setBounds (x, y, bw, h); x += bw + gap; };
        place (recBtn, 78);
        place (importBtn, 98);
        place (clearBtn, 88);
        place (fxBtn, 150);
        place (allBtn, 150);
        place (exportBtn, 130);
        place (monitorBtn, 130);

        infoLabel.setBounds (24, 384, w - 48, 20);
        meterIn.setBounds (w - 330, 18, 150, 14);
        meterOut.setBounds (w - 330, 38, 150, 14);
    }

protected:
    juce::Rectangle<int> getKnobArea() const override
    {
        auto a = getLocalBounds().reduced (22, 0);
        a.removeFromTop (414);
        a.removeFromBottom (14);
        return a;
    }

    void tick() override
    {
        meterIn.tick();
        meterOut.tick();
        if ((tickCount++ & 1) == 0)
            proc.renderIfNeeded();

        if (wasRecording && ! proc.isRecording())
            proc.stopRecording();
        wasRecording = proc.isRecording();

        refreshViews();
    }

    void refreshViews()
    {
        if (proc.clipVersion.load() != lastClipV)
        {
            lastClipV = proc.clipVersion.load();
            proc.getClipPeaks (tmp, 420);
            if (proc.getClipLength() > 0)
                clipView.setPeaks (tmp);
            else
                clipView.setPeaks ({});
        }
        if (proc.effectVersion.load() != lastFxV)
        {
            lastFxV = proc.effectVersion.load();
            proc.getEffectPeaks (tmp, 420);
            if (proc.getEffectLength() > 0)
                fxView.setPeaks (tmp);
            else
                fxView.setPeaks ({});
        }

        const double sr = proc.getEngineSampleRate();
        const int cl = proc.getClipLength();
        const float sylMs = proc.getParam ("syllable");
        if (cl > 0)
        {
            const float on = (float) proc.getOnset() / (float) cl;
            const float en = (float) ((double) proc.getOnset() + (double) sylMs * 0.001 * sr) / (float) cl;
            clipView.setMarkers (on, juce::jmin (1.0f, en));
        }
        else
            clipView.setMarkers (-1.0f, -1.0f);

        clipView.setPlayhead (proc.clipHead.load());
        fxView.setPlayhead (proc.fxHead.load());

        const bool rec = proc.isRecording();
        recBtn.setButtonText (rec ? "STOP" : "REC");
        recBtn.setColour (juce::TextButton::buttonColourId, rec && ((int) (animPhase * 4.0f) % 2 == 0) ? juce::Colour (0xffd0213a) : laf.findColour (juce::TextButton::buttonColourId));
        fxBtn.setButtonText (proc.getPreview() == 1 ? "DETENER" : juce::String::fromUTF8 ("ESCUCHAR EFECTO"));
        allBtn.setButtonText (proc.getPreview() == 2 ? "DETENER" : "ESCUCHAR TODO");

        if (cl > 0)
        {
            juce::String s = juce::String::fromUTF8 ("Audio: ") + juce::String ((double) cl / sr, 2) + " s   |   "
                             + juce::String::fromUTF8 ("Primera s\xC3\xADlaba en ") + juce::String ((double) proc.getOnset() / sr, 2) + " s   |   "
                             + "Efecto: " + juce::String ((double) proc.getEffectLength() / sr, 2) + " s   |   "
                             + juce::String::fromUTF8 ("Posici\xC3\xB3n del audio en el DAW: ") + juce::String (proc.getParam ("start"), 2) + " s";
            infoLabel.setText (s, juce::dontSendNotification);
        }
        else
        {
            infoLabel.setText (juce::String::fromUTF8 ("Sin audio. Este plugin no hace nada por s\xC3\xAD solo: carga o graba la voz y se genera el efecto."),
                               juce::dontSendNotification);
        }
    }

    void dragOutEffect()
    {
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (exportName + ".wav");
        if (proc.exportEffect (f))
            juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (f.getFullPathName()), false, this);
    }

    ClipToolProcessor& proc;
    galaxy::WaveformView clipView, fxView;
    galaxy::LevelMeter meterIn, meterOut;
    juce::String exportName;
    juce::TextButton recBtn { "REC" }, importBtn { "IMPORTAR" }, clearBtn { "LIMPIAR" },
                     fxBtn { "ESCUCHAR EFECTO" }, allBtn { "ESCUCHAR TODO" }, exportBtn { "EXPORTAR WAV" };
    juce::ToggleButton monitorBtn { "MONITOR VOZ" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monitorAtt;
    juce::Label infoLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<float> tmp;
    int lastClipV = -1, lastFxV = -1, tickCount = 0;
    bool wasRecording = false;
};
