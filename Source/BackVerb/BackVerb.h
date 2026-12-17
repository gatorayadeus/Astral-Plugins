#pragma once

#include "../Common/ClipTool.h"

// BACKVERB: reverb invertida sobre la primera silaba de un audio cargado.
class BackVerbProcessor : public ClipToolProcessor
{
public:
    BackVerbProcessor() : ClipToolProcessor (createLayout()) {}

    const juce::String getName() const override { return "BACKVERB"; }
    juce::AudioProcessorEditor* createEditor() override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

protected:
    Rendered renderEffect (const std::vector<float>& segment, float peakLevel, double sr) override;
};
