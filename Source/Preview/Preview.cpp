// Programa auxiliar: genera imagenes (PNG) de la interfaz de cada plugin para el instalador.
#include "../BackVerb/BackVerb.h"
#include "../StutterVox/StutterVox.h"
#include "../ChoirDrop/ChoirDrop.h"
#include "../VoMix/VoMix.h"
#include "../Tolo/Tolo.h"
#include "../Eclipse/Eclipse.h"
#include "../Common/DemoVoice.h"

static void savePng (const juce::Image& img, const juce::File& file)
{
    file.deleteFile();
    juce::FileOutputStream os (file);
    if (os.openedOk())
    {
        juce::PNGImageFormat png;
        png.writeImageToStream (img, os);
    }
}

static void renderEditor (juce::AudioProcessor& p, const juce::File& dir, const juce::String& name)
{
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    if (ed == nullptr)
        return;

    auto snap = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);

    // todas las vistas previas en el mismo formato (840 x 528)
    juce::Image canvas (juce::Image::ARGB, 840, 528, true);
    juce::Graphics g (canvas);
    g.fillAll (juce::Colour (0xff05040f));
    g.drawImageWithin (snap, 0, 0, 840, 528, juce::RectanglePlacement::centred);
    savePng (canvas, dir.getChildFile (name + ".png"));
}

static void renderPlugin (juce::AudioProcessor& p, const juce::File& dir, const juce::String& name)
{
    p.prepareToPlay (48000.0, 512);
    renderEditor (p, dir, name);
}

// BACKVERB y STUTTERVOX se muestran con una voz de ejemplo cargada (se ve el audio y el efecto generado)
static void renderClipTool (ClipToolProcessor& p, const juce::File& dir, const juce::String& name)
{
    p.prepareToPlay (48000.0, 512);
    p.loadBuffer (makeDemoVoice (48000.0), 48000.0);
    renderEditor (p, dir, name);
}

static galaxy::Theme astralTheme()
{
    galaxy::Theme t;
    t.main  = juce::Colour (0xff7a4dff);
    t.light = juce::Colour (0xffc9b8ff);
    t.deep1 = juce::Colour (0xff060316);
    t.deep2 = juce::Colour (0xff1b0a52);
    return t;
}

static void renderBanner (const juce::File& dir)
{
    const int W = 328, H = 628;
    juce::Image img (juce::Image::ARGB, W, H, true);
    juce::Graphics g (img);
    const auto t = astralTheme();

    galaxy::drawBackdrop (g, (float) W, (float) H, t, true, 777, 170);
    galaxy::drawPlanet (g, 164.0f, 140.0f, 32.0f, t);

    g.setColour (juce::Colours::white);
    g.setFont (galaxy::makeFont (36.0f, juce::Font::bold));
    g.drawText ("ASTRAL", 0, 205, W, 40, juce::Justification::centred);
    g.drawText ("AUDIO", 0, 241, W, 40, juce::Justification::centred);
    g.setFont (galaxy::makeFont (13.0f));
    g.setColour (t.light);
    g.drawText ("VST3 PLUGINS", 0, 286, W, 18, juce::Justification::centred);

    struct Item { const char* name; juce::uint32 col; };
    const Item items[] = { { "BACKVERB", 0xff3d7bff }, { "STUTTERVOX", 0xff9b4dff }, { "CHOIRDROP", 0xff35d46b },
                           { "VO-MIX", 0xffff4fa3 },   { "TOLO", 0xffffa31a },       { "ECLIPSE", 0xffff8a1f } };
    int y = 340;
    for (auto& it : items)
    {
        g.setColour (juce::Colour (it.col));
        g.fillEllipse (62.0f, (float) y + 4.0f, 11.0f, 11.0f);
        g.setColour (juce::Colours::white);
        g.setFont (galaxy::makeFont (16.0f, juce::Font::bold));
        g.drawText (it.name, 86, y, 200, 20, juce::Justification::centredLeft);
        y += 38;
    }
    savePng (img, dir.getChildFile ("banner.png"));
}

static void renderIcon (const juce::File& dir)
{
    const int W = 110, H = 116;
    juce::Image img (juce::Image::ARGB, W, H, true);
    juce::Graphics g (img);
    const auto t = astralTheme();
    galaxy::drawBackdrop (g, (float) W, (float) H, t, false, 31, 140);
    galaxy::drawPlanet (g, 55.0f, 58.0f, 17.0f, t);
    savePng (img, dir.getChildFile ("icon.png"));
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;

    const juce::String outArg = argc > 1 ? juce::String (argv[1]) : juce::String ("previews");
    auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (outArg);
    dir.createDirectory();

    { BackVerbProcessor p;   renderClipTool (p, dir, "BACKVERB"); }
    { StutterVoxProcessor p; renderClipTool (p, dir, "STUTTERVOX"); }
    { ChoirDropProcessor p;  p.prepareToPlay (48000.0, 512); p.loadClipFromBuffer (makeDemoVoice (48000.0), 48000.0); renderEditor (p, dir, "CHOIRDROP"); }
    { VoMixProcessor p;      renderPlugin (p, dir, "VOMIX"); }
    { ToloProcessor p;       renderPlugin (p, dir, "TOLO"); }
    { EclipseProcessor p;    renderPlugin (p, dir, "ECLIPSE"); }

    renderBanner (dir);
    renderIcon (dir);
    return 0;
}
