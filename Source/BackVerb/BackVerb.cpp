#include "BackVerb.h"

using namespace galaxy;

//==============================================================================
class BackVerbEditor : public ClipToolEditor
{
public:
    explicit BackVerbEditor (BackVerbProcessor& p)
        : ClipToolEditor (p, makeTheme(), "REVERSE REVERB  -  primera silaba", "BACKVERB_efecto", 5,
                          { { "length", "LENGTH" }, { "size", "SIZE" }, { "damp", "DAMPING" }, { "tone", "TONE" },
                            { "width", "WIDTH" }, { "syllable", "SYLLABLE" }, { "gap", "GAP" }, { "level", "LEVEL" },
                            { "start", "CLIP START" } })
    {
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff3d7bff);
        t.light    = juce::Colour (0xff9bd4ff);
        t.deep1    = juce::Colour (0xff040a22);
        t.deep2    = juce::Colour (0xff0b2160);
        t.title    = "BACKVERB";
        t.subtitle = "REVERSE REVERB SWELL  -  ASTRAL EDITION";
        return t;
    }
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BackVerbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("length", "Length", 0.3f, 4.0f, 1.6f, " s", 2));
    layout.add (makeFloat ("size",   "Size",   0.0f, 100.0f, 75.0f, " %"));
    layout.add (makeFloat ("damp",   "Damping", 0.0f, 100.0f, 35.0f, " %"));
    layout.add (makeFloat ("tone",   "Tone",   1000.0f, 20000.0f, 9000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("width",  "Width",  0.0f, 100.0f, 100.0f, " %"));
    ClipToolProcessor::addCommonParams (layout);
    return layout;
}

// Clasico "reverse reverb": se invierte la silaba, se le aplica reverb, y se invierte el
// resultado. La cola invertida crece y termina justo donde empieza la silaba real.
BackVerbProcessor::Rendered BackVerbProcessor::renderEffect (const std::vector<float>& syl, float peakLevel, double sr)
{
    Rendered out;
    const int segLen = (int) syl.size();
    if (segLen < 16)
        return out;

    const int tail = juce::jmax (256, (int) ((double) getParam ("length") * sr));
    const int total = segLen + tail;

    std::vector<float> wl ((size_t) total, 0.0f);
    const int fade = juce::jmax (1, (int) (0.003 * sr));
    for (int i = 0; i < segLen; ++i)
    {
        float v = syl[(size_t) (segLen - 1 - i)];
        const int d = juce::jmin (i, segLen - 1 - i);
        if (d < fade)
            v *= (float) d / (float) fade;
        wl[(size_t) i] = v;
    }
    std::vector<float> wr = wl;

    juce::Reverb rv;
    rv.setSampleRate (sr);
    juce::Reverb::Parameters rp;
    rp.roomSize = getParam ("size") * 0.01f;
    rp.damping = getParam ("damp") * 0.01f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    rv.setParameters (rp);
    rv.processStereo (wl.data(), wr.data(), total);

    out.l.assign ((size_t) tail, 0.0f);
    out.r.assign ((size_t) tail, 0.0f);
    for (int j = 0; j < tail; ++j)
    {
        out.l[(size_t) j] = wl[(size_t) (total - 1 - j)];
        out.r[(size_t) j] = wr[(size_t) (total - 1 - j)];
    }

    astral::Biquad lpL;
    lpL.lowpass (sr, getParam ("tone"), 0.707f);
    astral::Biquad lpR = lpL;
    const float width = getParam ("width") * 0.01f;
    const int fadeIn = juce::jmax (1, (int) (0.02 * sr));
    float peak = 1.0e-9f;

    for (int j = 0; j < tail; ++j)
    {
        float a = lpL.process (out.l[(size_t) j]);
        float b = lpR.process (out.r[(size_t) j]);
        const float m = 0.5f * (a + b);
        const float s = 0.5f * (a - b) * width;
        a = m + s;
        b = m - s;
        if (j < fadeIn)
        {
            const float k = (float) j / (float) fadeIn;
            a *= k;
            b *= k;
        }
        out.l[(size_t) j] = a;
        out.r[(size_t) j] = b;
        peak = juce::jmax (peak, std::abs (a), std::abs (b));
    }

    const float scale = juce::jmax (0.05f, peakLevel) * 0.7f / peak;
    for (int j = 0; j < tail; ++j)
    {
        out.l[(size_t) j] *= scale;
        out.r[(size_t) j] *= scale;
    }
    return out;
}

juce::AudioProcessorEditor* BackVerbProcessor::createEditor()
{
    return new BackVerbEditor (*this);
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BackVerbProcessor();
}
#endif
