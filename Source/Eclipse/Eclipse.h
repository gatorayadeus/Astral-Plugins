#pragma once

#include "../Common/Galaxy.h"
#include "../Common/Dsp.h"
#include <array>
#include <atomic>
#include <vector>

// ECLIPSE: casete / cinta / vinilo lo-fi con TAPE STOP y 10 presets. Pensado para dar caracter
// vintage a voces, beats y samples (se oye claramente: oscilacion de velocidad, saturacion, siseo, chasquidos).
class EclipseProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kNumPresets = 10;
    static constexpr int kNumParams = 10;

    EclipseProcessor();
    ~EclipseProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ECLIPSE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return kNumPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::StringArray getPresetNames();

    juce::AudioProcessorValueTreeState apvts;
    galaxy::Meters meters;
    std::atomic<float> tapeSpeed { 1.0f };

private:
    double sampleRate = 44100.0;
    int currentPreset = 0;

    std::array<astral::DelayLine, 2> dl;
    std::array<astral::Biquad, 2> lp, hp, bump, hiss;
    float wowPhase = 0.0f, wowPhase2 = 0.0f, flutPhase = 0.0f, flutPhase2 = 0.0f, walk = 0.0f;
    float crk = 0.0f, speed = 1.0f, dCur = 0.0f;
    int holdCount = 0;
    float held[2] = { 0.0f, 0.0f };
    juce::Random rng { 31337 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EclipseProcessor)
};
