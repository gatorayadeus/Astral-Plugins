#pragma once

// "Cerebro" local de VO-MIX: entiende ordenes escritas (espanol/ingles), sin internet y gratis.

#include "../Common/Galaxy.h"
#include <vector>

namespace vomix
{
constexpr int kNumParams = 24;

inline const char* const* paramIds()
{
    static const char* const ids[kNumParams] = {
        "tune", "key", "scale", "hpf", "low", "mud", "pres", "air", "deess", "thresh", "ratio", "attack",
        "release", "makeup", "drive", "dbl", "dtime", "dfeed", "dmix", "rsize", "rpre", "rmix", "output", "mix" };
    return ids;
}

struct Style
{
    const char* name;
    const char* aliases;   // separados por '|', minusculas y sin acentos
    float v[kNumParams];   // mismo orden que paramIds()
};

// Aproximaciones: estilos de procesamiento tipicos de cada genero/artista, no copias exactas de sus cadenas.
inline const std::vector<Style>& styles()
{
    //                                    tune key sc  hpf  low  mud  pres air  dess thr   rat  att  rel  mk  drv  dbl dtm dfd dmx rsz rpre rmx out mix
    static const std::vector<Style> s = {
        { "Rap",              "rap|hip hop|hiphop",          { 0,  0, 0, 100, 1.0f, -3.0f, 3.0f, 3.0f, 40, -20, 4.0f, 8, 120, 5, 20, 20, 1, 20, 12, 25, 20, 10, 0, 100 } },
        { "Trap",             "trap",                        { 40, 0, 0, 110, 1.0f, -3.0f, 3.0f, 4.0f, 45, -20, 4.5f, 6, 110, 6, 25, 40, 1, 30, 18, 35, 25, 14, 0, 100 } },
        { "R&B",              "rnb|r n b|r and b|soul",      { 15, 0, 0, 90,  2.0f, -2.0f, 2.0f, 4.0f, 45, -22, 3.0f, 15, 180, 4, 10, 35, 2, 30, 15, 55, 30, 22, 0, 100 } },
        { "Reggaeton",        "reggaeton|perreo|urbano", { 55, 0, 0, 110, 0.0f, -3.0f, 3.5f, 4.0f, 45, -20, 4.5f, 5, 100, 6, 15, 40, 1, 30, 16, 35, 25, 14, 0, 100 } },
        { "Pop",              "pop",                         { 25, 0, 0, 100, 1.0f, -2.0f, 2.5f, 4.5f, 45, -22, 3.5f, 10, 150, 4, 8, 35, 1, 22, 10, 40, 25, 16, 0, 100 } },
        { "Corridos tumbados","corrido|corridos|tumbado|tumbados|belico", { 20, 0, 0, 110, 1.0f, -2.5f, 4.0f, 2.5f, 40, -21, 3.5f, 10, 140, 5, 25, 25, 4, 15, 10, 30, 15, 10, 0, 100 } },
        { "Regional mexicano","regional|regional mexicano|banda|norteno|sierreno", { 0, 0, 0, 100, 1.5f, -2.0f, 3.5f, 2.0f, 35, -20, 3.5f, 12, 160, 4, 20, 15, 4, 12, 8, 28, 20, 12, 0, 100 } },
        { "Junior H",         "junior h|junior|jr h|sad boyz|sad boys", { 15, 0, 0, 115, 1.0f, -3.0f, 4.5f, 3.0f, 40, -22, 4.0f, 8, 130, 6, 28, 25, 4, 15, 10, 28, 15, 9, 0, 100 } },
        { "Peso Pluma",       "peso pluma|pluma|hassan",     { 25, 0, 0, 110, 0.5f, -3.0f, 4.5f, 3.5f, 42, -21, 4.0f, 7, 120, 6, 32, 28, 4, 18, 12, 25, 15, 8, 0, 100 } },
        { "Fuerza Regida",    "fuerza regida|regida|jop",    { 10, 0, 0, 105, 1.0f, -2.5f, 5.0f, 3.0f, 40, -22, 5.0f, 6, 120, 6, 30, 20, 4, 14, 9, 20, 12, 8, 0, 100 } },
        { "Bad Bunny",        "bad bunny|benito|conejo malo", { 45, 0, 0, 100, 1.5f, -3.0f, 3.0f, 3.5f, 45, -20, 4.0f, 6, 110, 6, 22, 45, 1, 28, 18, 40, 25, 16, 0, 100 } },
        { "Omar Courtz",      "omar courtz|courtz|omar",     { 35, 0, 0, 95,  1.0f, -2.5f, 2.5f, 4.5f, 45, -22, 3.5f, 10, 160, 5, 15, 45, 2, 32, 18, 55, 30, 22, 0, 100 } },
        { "Rusowsky",         "rusowsky|rusow|ruso",         { 70, 0, 0, 140, -1.0f, -1.0f, 5.0f, 5.0f, 35, -24, 6.0f, 4, 100, 8, 65, 50, 3, 40, 20, 45, 20, 25, 0, 100 } },
        { "Drake",            "drake|drizzy",                { 5,  0, 0, 90,  2.0f, -2.0f, 2.0f, 2.0f, 45, -24, 3.5f, 10, 160, 5, 8, 15, 1, 18, 10, 25, 20, 10, 0, 100 } },
        { "Travis Scott",     "travis scott|travis|cactus jack", { 85, 0, 0, 100, 1.0f, -2.0f, 2.0f, 4.0f, 40, -22, 5.0f, 6, 110, 7, 35, 55, 1, 42, 28, 60, 30, 28, 0, 100 } },
        { "The Weeknd",       "the weeknd|weeknd|abel",      { 25, 0, 0, 95,  1.0f, -2.0f, 3.0f, 6.0f, 45, -22, 3.5f, 10, 160, 5, 12, 40, 2, 35, 20, 70, 35, 30, 0, 100 } },
        { "Billie Eilish",    "billie eilish|billie|eilish", { 0,  0, 0, 120, 3.0f, -1.0f, 1.5f, 3.0f, 55, -26, 5.0f, 4, 200, 8, 8, 35, 4, 10, 6, 20, 10, 8, 0, 100 } },
    };
    return s;
}

//==============================================================================
inline float getVal (juce::AudioProcessorValueTreeState& a, const char* id)
{
    return a.getRawParameterValue (id)->load();
}

inline void setVal (juce::AudioProcessorValueTreeState& a, const char* id, float real)
{
    if (auto* p = a.getParameter (id))
    {
        const auto r = p->getNormalisableRange();
        real = juce::jlimit (r.start, r.end, real);
        p->setValueNotifyingHost (p->convertTo0to1 (real));
    }
}

inline void applyStyle (juce::AudioProcessorValueTreeState& a, int index)
{
    const auto& all = styles();
    if (index < 0 || index >= (int) all.size())
        return;
    for (int i = 0; i < kNumParams; ++i)
        setVal (a, paramIds()[i], all[(size_t) index].v[i]);
}

//==============================================================================
// Texto -> minusculas, sin acentos ni signos
inline juce::String cleanText (const juce::String& raw)
{
    juce::String s = raw.toLowerCase().replace ("&", "n");
    juce::String out;
    for (int i = 0; i < s.length(); ++i)
    {
        juce::juce_wchar c = s[i];
        switch ((int) c)
        {
            case 0xe1: case 0xe0: case 0xe4: c = 'a'; break;
            case 0xe9: case 0xe8: case 0xeb: c = 'e'; break;
            case 0xed: case 0xec: case 0xef: c = 'i'; break;
            case 0xf3: case 0xf2: case 0xf6: c = 'o'; break;
            case 0xfa: case 0xf9: case 0xfc: c = 'u'; break;
            case 0xf1: c = 'n'; break;
            default: break;
        }
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '#';
        out += juce::String::charToString (ok ? c : (juce::juce_wchar) ' ');
    }
    return out;
}

inline bool hasAny (const juce::String& text, const char* alternatives)
{
    juce::StringArray alts;
    alts.addTokens (juce::String (alternatives), "|", "");
    for (auto& a : alts)
        if (a.isNotEmpty() && text.contains (a))
            return true;
    return false;
}

inline bool noteFromToken (const juce::String& t, int& pc)
{
    struct N { const char* n; int pc; };
    static const N names[] = { { "do", 0 }, { "re", 2 }, { "mi", 4 }, { "fa", 5 }, { "sol", 7 }, { "la", 9 }, { "si", 11 },
                               { "c", 0 }, { "d", 2 }, { "e", 4 }, { "f", 5 }, { "g", 7 }, { "a", 9 }, { "b", 11 } };

    auto lookup = [&] (const juce::String& s, int& out)
    {
        for (auto& n : names)
            if (s == n.n)
            {
                out = n.pc;
                return true;
            }
        return false;
    };

    if (lookup (t, pc))
        return true;
    if (t.endsWithChar ('#') && t.length() >= 2 && lookup (t.dropLastCharacters (1), pc))
    {
        pc = (pc + 1) % 12;
        return true;
    }
    if (t.endsWithChar ('b') && t.length() >= 2 && lookup (t.dropLastCharacters (1), pc))
    {
        pc = (pc + 11) % 12;
        return true;
    }
    return false;
}

inline bool parseKey (const juce::StringArray& tokens, int& keyOut, int& minorOut)
{
    const int n = tokens.size();
    for (int i = 0; i < n; ++i)
    {
        int pc = 0;
        if (! noteFromToken (tokens[i], pc))
            continue;

        int j = i + 1;
        if (j < n && (tokens[j] == "sostenido" || tokens[j] == "sharp"))
        {
            pc = (pc + 1) % 12;
            ++j;
        }
        else if (j < n && (tokens[j] == "bemol" || tokens[j] == "flat"))
        {
            pc = (pc + 11) % 12;
            ++j;
        }

        if (j < n)
        {
            const auto& m = tokens[j];
            if (m == "menor" || m == "minor" || m == "min")
            {
                keyOut = pc;
                minorOut = 1;
                return true;
            }
            if (m == "mayor" || m == "major" || m == "maj")
            {
                keyOut = pc;
                minorOut = 0;
                return true;
            }
        }
    }
    return false;
}

struct Rule
{
    const char* words;
    const char* id1;
    float d1;
    const char* id2;
    float d2;
    const char* say;
};

inline const std::vector<Rule>& rules()
{
    static const std::vector<Rule> r = {
        { "mas aire|more air|mas brillo|brighter|mas brillante", "air", 3.0f, nullptr, 0.0f, "más aire" },
        { "menos aire|less air|menos brillo|mas oscura|mas opaca|darker", "air", -3.0f, nullptr, 0.0f, "menos aire" },
        { "mas graves|mas grave|mas bajos|mas cuerpo|more bass|more body|mas gruesa|mas calida", "low", 2.5f, nullptr, 0.0f, "más graves" },
        { "menos graves|menos grave|menos bajos|less bass|menos cuerpo|mas delgada", "low", -2.5f, nullptr, 0.0f, "menos graves" },
        { "menos lodo|menos embarrada|menos tapada|less mud|mas claridad|mas clara|more clarity|clearer", "mud", -3.0f, nullptr, 0.0f, "menos lodo en medios" },
        { "mas presencia|mas adelante|mas al frente|more presence|mas definida|mas cortante|mas forward", "pres", 3.0f, nullptr, 0.0f, "más presencia" },
        { "menos dura|menos duro|menos agresiva|menos agudo|less harsh|menos chillona|menos filo|harsh", "pres", -3.0f, "deess", 10.0f, "menos dureza" },
        { "sibilancia|sibilante|esses|menos s |silbido|de ess|deess", "deess", 20.0f, nullptr, 0.0f, "más de-esser" },
        { "mas reverb|more reverb|mas espacio|mas ambiente|mas cola|mas estadio|more space", "rmix", 8.0f, "rsize", 8.0f, "más reverb" },
        { "menos reverb|less reverb|menos espacio|menos ambiente|mas seca|more dry", "rmix", -8.0f, "rsize", -5.0f, "menos reverb" },
        { "sin reverb|no reverb|quita la reverb|quitar reverb", "rmix", -100.0f, nullptr, 0.0f, "sin reverb" },
        { "mas delay|more delay|mas eco|more echo", "dmix", 8.0f, nullptr, 0.0f, "más delay" },
        { "menos delay|less delay|menos eco", "dmix", -8.0f, nullptr, 0.0f, "menos delay" },
        { "sin delay|sin eco|no delay|quita el delay|quitar delay", "dmix", -100.0f, nullptr, 0.0f, "sin delay" },
        { "mas compresion|mas comprimida|more compression|mas pegada|mas pareja|squash", "thresh", -4.0f, "ratio", 1.0f, "más compresión" },
        { "menos compresion|menos comprimida|less compression|mas natural|mas dinamica|more dynamic", "thresh", 4.0f, "ratio", -1.0f, "menos compresión" },
        { "mas saturacion|mas sucia|mas distorsion|mas grit|more drive|mas crunch|mas analogica|mas calor", "drive", 12.0f, nullptr, 0.0f, "más saturación" },
        { "menos saturacion|menos distorsion|menos sucia|less drive|mas limpia|mas limpio|mas clean", "drive", -12.0f, nullptr, 0.0f, "menos saturación" },
        { "mas doble|mas doblada|doblame|dobla la voz|doblar la voz|hazla doble|mas ancha|mas ancho|wider|mas capas|mas voces|mas coros", "dbl", 12.0f, nullptr, 0.0f, "más doblaje" },
        { "menos doble|menos doblada|menos ancha|menos ancho|narrower|sin doble|sin doblaje", "dbl", -12.0f, nullptr, 0.0f, "menos doblaje" },
        { "mas fuerte|mas volumen|louder|sube el volumen|subele", "output", 2.0f, nullptr, 0.0f, "más volumen" },
        { "mas bajito|menos volumen|quieter|baja el volumen|bajale", "output", -2.0f, nullptr, 0.0f, "menos volumen" },
        { "mas autotune|more autotune|mas afinada|mas afinacion", "tune", 15.0f, nullptr, 0.0f, "más autotune" },
        { "menos autotune|less autotune|menos afinada|menos afinacion", "tune", -15.0f, nullptr, 0.0f, "menos autotune" },
    };
    return r;
}

inline juce::String runAssistant (juce::AudioProcessorValueTreeState& a, const juce::String& raw)
{
    const juce::String cleaned = cleanText (raw);
    const juce::String text = " " + cleaned + " ";

    float mult = 1.0f;
    if (hasAny (text, " mucho | muy |bastante|a lot|very|super|demasiado"))
        mult = 2.0f;
    else if (hasAny (text, "poco|poquito|ligeramente|slightly|little"))
        mult = 0.5f;

    juce::String styleName;
    juce::StringArray said;
    bool touchedTune = false;

    if (hasAny (text, " reset |restablecer|desde cero|default"))
    {
        applyStyle (a, 0);
        styleName = "Rap (base)";
    }
    else
    {
        int best = -1, bestLen = 0;
        const auto& all = styles();
        for (int i = 0; i < (int) all.size(); ++i)
        {
            juce::StringArray aliases;
            aliases.addTokens (juce::String (all[(size_t) i].aliases), "|", "");
            for (auto& al : aliases)
            {
                const juce::String alc = cleanText (al).trim();
                if (alc.isNotEmpty() && text.contains (" " + alc + " ") && alc.length() > bestLen)
                {
                    best = i;
                    bestLen = alc.length();
                }
            }
        }
        if (best >= 0)
        {
            applyStyle (a, best);
            styleName = all[(size_t) best].name;
        }
    }

    for (auto& rule : rules())
    {
        if (! hasAny (text, rule.words))
            continue;

        const bool big = std::abs (rule.d1) >= 100.0f;
        setVal (a, rule.id1, getVal (a, rule.id1) + rule.d1 * (big ? 1.0f : mult));
        if (rule.id2 != nullptr)
            setVal (a, rule.id2, getVal (a, rule.id2) + rule.d2 * mult);
        if (juce::String (rule.id1) == "tune")
            touchedTune = true;
        said.add (juce::String::fromUTF8 (rule.say));
    }

    // autotune y tonalidad
    const bool noAuto = hasAny (text, "sin autotune|sin auto tune|quita el autotune|quitar autotune|no autotune|sin afinar|tune off|sin tune");
    const bool wantAuto = ! noAuto && ! touchedTune
                          && hasAny (text, "autotune|auto tune|afinar|afina |afinada|afinacion|pitch correct|t pain|robot");

    juce::StringArray tokens;
    tokens.addTokens (cleaned, " ", "");
    tokens.removeEmptyStrings();

    int key = 0, minor = 0;
    const bool hasKey = parseKey (tokens, key, minor);

    if (noAuto)
    {
        setVal (a, "tune", 0.0f);
        said.add ("sin autotune");
    }
    else
    {
        if (hasKey)
        {
            static const char* const names[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
            setVal (a, "key", (float) key);
            setVal (a, "scale", minor ? 2.0f : 1.0f);
            if (getVal (a, "tune") < 40.0f)
                setVal (a, "tune", 60.0f);
            said.add (juce::String ("tonalidad ") + names[key] + (minor ? " menor" : " mayor") + " con autotune");
        }
        else if (wantAuto)
        {
            if (getVal (a, "tune") < 40.0f)
                setVal (a, "tune", 60.0f);
            said.add ("autotune activado");
        }
    }

    juce::String reply;
    if (styleName.isNotEmpty())
        reply += juce::String::fromUTF8 ("Estilo ") + styleName + juce::String::fromUTF8 (" cargado (aproximación). ");
    if (! said.isEmpty())
        reply += juce::String::fromUTF8 ("Ajusté: ") + said.joinIntoString (", ") + ".";

    if (reply.isEmpty())
        reply = juce::String::fromUTF8 ("No te entendí. Prueba con: \"hazme sonar como Junior H\", \"más aire\", "
                                        "\"menos reverb\", \"autotune re menor\" o \"más compresión\".");
    return reply;
}

} // namespace vomix
