// Pruebas automaticas: comprueban que cada plugin realmente HACE algo, sin errores numericos,
// y que BACKVERB / STUTTERVOX colocan su efecto justo antes de la primera silaba.
#include "../Source/BackVerb/BackVerb.h"
#include "../Source/StutterVox/StutterVox.h"
#include "../Source/ChoirDrop/ChoirDrop.h"
#include "../Source/VoMix/VoMix.h"
#include "../Source/VoMix/Assistant.h"
#include "../Source/Tolo/Tolo.h"
#include "../Source/Eclipse/Eclipse.h"
#include "../Source/Common/DemoVoice.h"
#include <cstdio>
#include <functional>

static int failures = 0;

static void check (bool cond, const char* msg)
{
    std::printf ("  [%s] %s\n", cond ? " OK  " : "FALLA", msg);
    if (! cond)
        ++failures;
}

struct Stats
{
    double rms = 0.0;
    bool finite = true;
    std::vector<float> mono;
};

struct TestPlayHead : public juce::AudioPlayHead
{
    juce::int64 samplePos = 0;
    bool playing = true;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setIsPlaying (playing);
        info.setTimeInSamples (samplePos);
        info.setBpm (120.0);
        return info;
    }
};

static Stats run (juce::AudioProcessor& p, int total, int block, const std::function<float (int)>& gen,
                  juce::MidiBuffer* firstMidi = nullptr, TestPlayHead* ph = nullptr, juce::int64 hostStart = 0)
{
    Stats s;
    juce::AudioBuffer<float> buf (2, block);
    double sum = 0.0;
    int count = 0;

    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
                buf.setSample (c, i, gen (pos + i));

        juce::MidiBuffer midi;
        if (pos == 0 && firstMidi != nullptr)
            midi = *firstMidi;
        if (ph != nullptr)
            ph->samplePos = hostStart + pos;

        p.processBlock (buf, midi);

        for (int i = 0; i < n; ++i)
        {
            const float l = buf.getSample (0, i), r = buf.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r))
                s.finite = false;
            const float m = 0.5f * (l + r);
            s.mono.push_back (m);
            sum += (double) m * (double) m;
            ++count;
        }
    }
    s.rms = count > 0 ? std::sqrt (sum / (double) count) : 0.0;
    return s;
}

static double energy (const std::vector<float>& v, juce::int64 a, juce::int64 b)
{
    a = juce::jmax ((juce::int64) 0, a);
    b = juce::jmin ((juce::int64) v.size(), b);
    double e = 0.0;
    for (juce::int64 i = a; i < b; ++i)
        e += std::abs ((double) v[(size_t) i]);
    return e;
}

static double rmsDiff (const std::vector<float>& a, const std::vector<float>& b)
{
    const size_t n = juce::jmin (a.size(), b.size());
    double s = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double d = (double) a[i] - (double) b[i];
        s += d * d;
    }
    return n > 0 ? std::sqrt (s / (double) n) : 0.0;
}

static auto sineGen (double sr, double f, double amp)
{
    return [sr, f, amp] (int i) { return (float) (amp * std::sin (6.283185307179586 * f * (double) i / sr)); };
}

//==============================================================================
static void testClipTool (ClipToolProcessor& p, const char* name, std::function<void()> configure)
{
    std::printf ("\n== %s ==\n", name);
    const double sr = 48000.0;
    p.prepareToPlay (sr, 512);

    // 1) sin audio cargado, el plugin no hace nada por si solo (insert transparente)
    {
        auto gen = sineGen (sr, 220.0, 0.4);
        auto out = run (p, 24000, 512, gen);
        std::vector<float> ref;
        for (int i = 0; i < 24000; ++i)
            ref.push_back (gen (i));
        check (out.finite, "salida sin NaN/inf");
        check (rmsDiff (out.mono, ref) < 1.0e-6, "sin audio cargado: pasa el audio sin cambios (no genera efecto por si solo)");
    }

    // 2) con audio cargado se genera el efecto
    p.loadBuffer (makeDemoVoice (sr), sr);
    configure();
    p.renderNow();

    const int fxLen = p.getEffectLength();
    const int onset = p.getOnset();
    std::printf ("  info: onset=%d muestras, efecto=%d muestras\n", onset, fxLen);
    check (p.getClipLength() > 0, "el audio se cargo");
    check (fxLen > 1000, "se genero el efecto");
    check (onset > 4000 && onset < 30000, "se detecto la primera silaba (~0.35 s)");

    // 3) el efecto suena sincronizado con el DAW: justo antes de la primera silaba y en silencio fuera de ahi
    TestPlayHead ph;
    p.setPlayHead (&ph);
    const int total = (int) (2.0 * sr);
    auto silence = [] (int) { return 0.0f; };
    auto out = run (p, total, 512, silence, nullptr, &ph, 0);
    const juce::int64 T = (juce::int64) onset - (juce::int64) fxLen;
    check (out.finite, "salida sincronizada sin NaN/inf");
    check (T >= 0, "el efecto cabe antes de la primera silaba");
    check (energy (out.mono, 0, T - 600) < 1.0e-4, "silencio antes del efecto");
    check (energy (out.mono, T + 100, (juce::int64) onset) > 1.0, "el efecto suena justo antes de la primera silaba");
    check (energy (out.mono, (juce::int64) onset + 1500, total) < 1.0e-3, "silencio despues (la voz original ya esta en la pista)");
    p.setPlayHead (nullptr);
}

//==============================================================================
static void testVoMix()
{
    std::printf ("\n== VO-MIX ==\n");
    const double sr = 48000.0;
    VoMixProcessor p;
    p.prepareToPlay (sr, 512);

    auto voice = makeDemoVoice (sr);
    auto gen = [&voice] (int i) { return voice[(size_t) (i % (int) voice.size())]; };
    const int total = (int) (2.0 * sr);

    std::vector<float> ref;
    for (int i = 0; i < total; ++i)
        ref.push_back (gen (i));

    // estilo por texto
    const auto reply = vomix::runAssistant (p.apvts, "hazme sonar como junior h con mas aire");
    std::printf ("  respuesta: %s\n", reply.toRawUTF8());
    check (reply.containsIgnoreCase ("Junior H"), "el asistente reconoce 'Junior H'");

    auto out = run (p, total, 512, gen);
    check (out.finite, "salida sin NaN/inf");
    check (out.rms > 0.01, "hay senal a la salida");
    check (rmsDiff (out.mono, ref) > 0.02, "el estilo CAMBIA el sonido de forma audible");

    // autotune por texto
    vomix::runAssistant (p.apvts, "autotune re menor");
    check (vomix::getVal (p.apvts, "tune") > 40.0f, "'autotune re menor' activa el autotune");
    auto out2 = run (p, total, 512, gen);
    check (out2.finite, "con autotune: sin NaN/inf");

    // A/B
    if (auto* b = p.apvts.getParameter ("bypass"))
        b->setValueNotifyingHost (1.0f);
    auto byp = run (p, total, 512, gen);
    check (rmsDiff (byp.mono, ref) < 1.0e-6, "BYPASS deja el audio igual al original");
}

static void testEclipse()
{
    std::printf ("\n== ECLIPSE ==\n");
    const double sr = 48000.0;
    EclipseProcessor p;
    p.prepareToPlay (sr, 512);
    auto gen = sineGen (sr, 330.0, 0.4);
    const int total = (int) (1.5 * sr);

    p.setCurrentProgram (1);   // Old Cassette
    auto out = run (p, total, 512, gen);
    std::vector<float> ref;
    for (int i = 0; i < total; ++i)
        ref.push_back (gen (i));
    check (out.finite, "salida sin NaN/inf");
    check (out.rms > 0.02, "hay senal a la salida");
    check (rmsDiff (out.mono, ref) > 0.03, "el preset cambia el sonido de forma audible");

    // tape stop: el nivel cae a casi cero mientras se mantiene
    p.prepareToPlay (sr, 512);
    p.setCurrentProgram (0);
    if (auto* t = p.apvts.getParameter ("tapestop"))
        t->setValueNotifyingHost (1.0f);
    auto stop = run (p, (int) (2.0 * sr), 512, gen);
    const double early = energy (stop.mono, 0, 4800);
    const double late = energy (stop.mono, (juce::int64) (1.7 * sr), (juce::int64) (2.0 * sr));
    check (stop.finite, "tape stop sin NaN/inf");
    check (late < early * 0.1, "TAPE STOP frena la cinta hasta casi silencio");
}

static void testTolo()
{
    std::printf ("\n== TOLO ==\n");
    const double sr = 48000.0;
    ToloProcessor p;
    p.prepareToPlay (sr, 512);

    juce::MidiBuffer m;
    m.addEvent (juce::MidiMessage::noteOn (1, 40, (juce::uint8) 100), 0);
    auto out = run (p, (int) (1.2 * sr), 512, [] (int) { return 0.0f; }, &m);

    check (out.finite, "salida sin NaN/inf");
    check (out.rms > 0.002, "la nota suena");

    // afinacion: MIDI 40 = 82.41 Hz
    const int start = (int) (0.30 * sr), len = 4096;
    int bestLag = 0;
    double best = -1.0e30;
    for (int lag = (int) (sr / 200.0); lag < (int) (sr / 50.0); ++lag)
    {
        double s = 0.0;
        for (int i = 0; i < len; ++i)
            s += (double) out.mono[(size_t) (start + i)] * (double) out.mono[(size_t) (start + i + lag)];
        if (s > best)
        {
            best = s;
            bestLag = lag;
        }
    }
    const double f = sr / (double) bestLag;
    std::printf ("  frecuencia medida: %.2f Hz (esperada 82.41 Hz)\n", f);
    check (std::abs (f - 82.41) / 82.41 < 0.04, "esta afinado (MI grave, 82.4 Hz)");
}

static void testChoir()
{
    std::printf ("\n== CHOIRDROP ==\n");
    const double sr = 48000.0;
    ChoirDropProcessor p;
    p.prepareToPlay (sr, 512);

    auto voice = makeDemoVoice (sr);
    auto gen = [&voice] (int i) { return voice[(size_t) (i % (int) voice.size())]; };
    const int total = (int) (2.0 * sr);

    auto out = run (p, total, 512, gen);
    check (out.finite, "salida sin NaN/inf");
    check (out.rms > 0.01, "hay senal a la salida");

    std::vector<float> ref;
    for (int i = 0; i < total; ++i)
        ref.push_back (0.5f * gen (i) * 0.5f);
    check (rmsDiff (out.mono, ref) > 0.02, "la multitud agrega capas audibles");
}

//==============================================================================
int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    {
        BackVerbProcessor p;
        testClipTool (p, "BACKVERB", [&p]
        {
            p.setParamReal ("length", 0.3f);
            p.setParamReal ("gap", 0.0f);
            p.setParamReal ("start", 0.0f);
        });
    }
    {
        StutterVoxProcessor p;
        testClipTool (p, "STUTTERVOX", [&p]
        {
            p.setParamReal ("repeats", 3.0f);
            p.setParamReal ("slice", 60.0f);
            p.setParamReal ("spacing", 0.0f);
            p.setParamReal ("gap", 0.0f);
            p.setParamReal ("start", 0.0f);
        });
    }

    testVoMix();
    testEclipse();
    testTolo();
    testChoir();

    std::printf ("\n%s (%d fallos)\n", failures == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY PRUEBAS QUE FALLARON", failures);
    return failures == 0 ? 0 : 1;
}
