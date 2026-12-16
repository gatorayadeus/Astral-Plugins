#pragma once

#include "../Common/Galaxy.h"
#include "../Common/Dsp.h"
#include <array>
#include <atomic>
#include <vector>

// TOLO: instrumento VST3 que imita un tololoche (contrabajo acustico de la musica regional mexicana).
// Cuerda con modelado fisico + caja de resonancia + "tum" de la pulsacion + "pop" de la cuerda contra el diapason.
class ToloProcessor : public juce::AudioProcessor
{
public:
    ToloProcessor();
    ~ToloProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TOLO"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    galaxy::Meters meters;
    std::atomic<float> activity { 0.0f };   // vibracion de las cuerdas en la interfaz

private:
    static constexpr int kVoices = 8;

    struct Voice
    {
        bool active = false, releasing = false;
        int note = -1;
        juce::uint32 age = 0;
        std::vector<float> line;
        int N = 4, w = 0;
        float k = 0.5f, g = 0.999f, relG = 0.98f, prev = 0.0f;
        float apA = 0.0f, apX = 0.0f, apY = 0.0f;
        float amp = 0.0f;
        float knock = 0.0f, knockLp = 0.0f;
        float pop = 0.0f, popHp = 0.0f, popLp = 0.0f;
        float subPhase = 0.0f, subInc = 0.0f, subAmp = 0.0f, subDecay = 0.999f;
    };

    void noteOn (int note, float velocity);
    void noteOff (int note);

    std::array<Voice, kVoices> voices;
    std::array<astral::Biquad, 5> body;
    astral::Biquad toneFilter, lowBoost;
    juce::Reverb reverb;
    juce::Random rng { 99 };
    double sampleRate = 44100.0;
    juce::uint32 counter = 0;

    // parametros copiados al iniciar notas
    float pTune = 0.0f, pDecay = 1.4f, pBright = 0.2f, pPluck = 0.22f, pHard = 0.3f, pKnock = 0.5f,
          pPop = 0.35f, pSub = 0.35f, pMute = 0.5f, pVel = 0.7f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToloProcessor)
};
