#pragma once

#include "../Common/ClipTool.h"

// STUTTERVOX: tartamudeo ("t-t-t-te") generado con el inicio de la primera silaba de un audio cargado.
class StutterVoxProcessor : public ClipToolProcessor
{
public:
    StutterVoxProcessor() : ClipToolProcessor (createLayout()) {}

    const juce::String getName() const override { return "STUTTERVOX"; }
    juce::AudioProcessorEditor* createEditor() override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

protected:
    Rendered renderEffect (const std::vector<float>& segment, float peakLevel, double sr) override;
    float segmentMs() const override { return juce::jmax (getParam ("syllable"), getParam ("slice") * 2.4f); }
};
