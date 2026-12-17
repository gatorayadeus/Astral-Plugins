#include "StutterVox.h"

using namespace galaxy;

//==============================================================================
class StutterVoxEditor : public ClipToolEditor
{
public:
    explicit StutterVoxEditor (StutterVoxProcessor& p)
        : ClipToolEditor (p, makeTheme(), "STUTTER  -  repeticiones antes de la primera silaba", "STUTTERVOX_efecto", 7,
                          { { "slice", "SLICE" }, { "repeats", "REPEATS" }, { "spacing", "SPACING" }, { "ramp", "RAMP" },
                            { "pitch", "PITCH" }, { "smooth", "SMOOTH" }, { "tone", "TONE" }, { "crush", "CRUSH" },
                            { "width", "WIDTH" }, { "syllable", "SOURCE" }, { "gap", "GAP" }, { "level", "LEVEL" },
                            { "start", "CLIP START" } })
    {
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff9b4dff);
        t.light    = juce::Colour (0xffe0b3ff);
        t.deep1    = juce::Colour (0xff0e041c);
        t.deep2    = juce::Colour (0xff2e0c58);
        t.title    = "STUTTERVOX";
        t.subtitle = "VOCAL STUTTER GENERATOR  -  ASTRAL EDITION";
        return t;
    }
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout StutterVoxProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("slice",   "Slice",   30.0f, 400.0f, 110.0f, " ms"));
    layout.add (makeInt   ("repeats", "Repeats", 2, 16, 6));
    layout.add (makeFloat ("spacing", "Spacing", 0.0f, 100.0f, 15.0f, " %"));
    layout.add (makeFloat ("ramp",    "Ramp",    -100.0f, 100.0f, 60.0f, " %"));
    layout.add (makeFloat ("pitch",   "Pitch",   -12.0f, 12.0f, 0.0f, " st", 1));
    layout.add (makeFloat ("smooth",  "Smooth",  1.0f, 30.0f, 4.0f, " ms", 1));
    layout.add (makeFloat ("tone",    "Tone",    800.0f, 20000.0f, 14000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("crush",   "Crush",   0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeFloat ("width",   "Width",   0.0f, 100.0f, 60.0f, " %"));
    ClipToolProcessor::addCommonParams (layout);
    return layout;
}

// Repite el inicio de la silaba varias veces, con rampa de volumen, cambio de tono opcional y ping-pong.
// La ultima repeticion termina justo donde empieza la silaba real.
StutterVoxProcessor::Rendered StutterVoxProcessor::renderEffect (const std::vector<float>& syl, float peakLevel, double sr)
{
    juce::ignoreUnused (peakLevel);
    Rendered out;
    const int avail = (int) syl.size();
    if (avail < 64)
        return out;

    const int N = juce::jlimit (2, 16, (int) getParam ("repeats"));
    const int sliceLen = juce::jlimit (32, juce::jmax (32, avail), (int) ((double) getParam ("slice") * 0.001 * sr));
    const int hop = sliceLen + (int) ((float) sliceLen * getParam ("spacing") * 0.01f);
    const int total = hop * (N - 1) + sliceLen;

    out.l.assign ((size_t) total, 0.0f);
    out.r.assign ((size_t) total, 0.0f);

    const float pitch = getParam ("pitch");
    const float ramp = getParam ("ramp") * 0.01f;
    const float width = getParam ("width") * 0.01f;
    const int fadeN = juce::jmax (1, (int) ((double) getParam ("smooth") * 0.001 * sr));

    for (int k = 0; k < N; ++k)
    {
        const float u = N > 1 ? (float) k / (float) (N - 1) : 0.0f;
        const float ratio = std::exp2 (pitch * u / 12.0f);
        const float pos = (float) (k + 1) / (float) N;
        const float gk = ramp >= 0.0f ? (1.0f - ramp) + ramp * pos : 1.0f + ramp * pos * 0.9f;
        const float pan = ((k % 2) == 0 ? -1.0f : 1.0f) * width;
        const float ang = (pan + 1.0f) * astral::kPi * 0.25f;
        const float gl = std::cos (ang) * 1.41421356f;
        const float gr = std::sin (ang) * 1.41421356f;

        for (int i = 0; i < sliceLen; ++i)
        {
            const float src = (float) i * ratio;
            const int i0 = (int) src;
            if (i0 + 1 >= avail)
                break;
            const float fr = src - (float) i0;
            const float s = syl[(size_t) i0] * (1.0f - fr) + syl[(size_t) (i0 + 1)] * fr;
            const int edge = juce::jmin (i, sliceLen - 1 - i);
            const float env = edge < fadeN ? (float) edge / (float) fadeN : 1.0f;
            const size_t idx = (size_t) (k * hop + i);
            out.l[idx] += s * env * gk * gl;
            out.r[idx] += s * env * gk * gr;
        }
    }

    const float crush = getParam ("crush") * 0.01f;
    const float levels = std::pow (2.0f, 16.0f - crush * 12.0f - 1.0f);
    const int holdN = 1 + (int) (crush * 10.0f);
    int holdCount = 0;
    float heldL = 0.0f, heldR = 0.0f;

    astral::Biquad lpL;
    lpL.lowpass (sr, getParam ("tone"), 0.707f);
    astral::Biquad lpR = lpL;

    for (size_t i = 0; i < out.l.size(); ++i)
    {
        float a = out.l[i], b = out.r[i];
        if (crush > 0.01f)
        {
            if (holdCount <= 0)
            {
                heldL = std::round (a * levels) / levels;
                heldR = std::round (b * levels) / levels;
                holdCount = holdN;
            }
            --holdCount;
            a = heldL;
            b = heldR;
        }
        out.l[i] = lpL.process (a);
        out.r[i] = lpR.process (b);
    }
    return out;
}

juce::AudioProcessorEditor* StutterVoxProcessor::createEditor()
{
    return new StutterVoxEditor (*this);
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StutterVoxProcessor();
}
#endif
