#pragma once

#include "../Common/Galaxy.h"
#include "../Common/Dsp.h"
#include <array>
#include <atomic>
#include <vector>

// CHOIRDROP: convierte una voz en un canto de estadio / multitud (sin armonias ni cambios de tono).
class ChoirDropProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kMaxVoices = 32;

    ChoirDropProcessor();
    ~ChoirDropProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CHOIRDROP"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- Clip de voz (se llama desde la interfaz)
    bool loadClipFromFile (const juce::File& file);
    void loadClipFromBuffer (std::vector<float> mono, double fileSr);
    void clearClip();
    void startRecording();
    void stopRecording();
    bool isRecording() const { return recording.load(); }
    void setPreview (bool shouldPlay) { preview.store (shouldPlay); }
    bool isPreviewing() const { return preview.load(); }
    int getClipLength() const { return clipLength.load(); }
    void getClipPeaks (std::vector<float>& peaks, int bins);
    double getEngineSampleRate() const { return sampleRate; }

    juce::AudioProcessorValueTreeState apvts;
    galaxy::Meters meters;
    std::atomic<int> clipVersion { 0 };
    std::atomic<float> clipHead { -1.0f };

private:
    struct Voice
    {
        float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f, r4 = 0.0f;
        float phase = 0.0f, lp = 0.0f;
        float base = 0.0f, depth = 0.0f, inc = 0.0f, coef = 1.0f, gain = 1.0f, gL = 0.7f, gR = 0.7f;
    };

    std::array<Voice, kMaxVoices> voices;
    astral::DelayLine ring, echoL, echoR;
    juce::Reverb reverb;
    juce::Random rng { 1234 };

    double sampleRate = 44100.0;
    float envFollow = 0.0f, roarLp = 0.0f, echoLpL = 0.0f, echoLpR = 0.0f, crowdLpL = 0.0f, crowdLpR = 0.0f;

    double clipPos = 0.0;
    bool wasPlaying = false, clipPlaying = false;
    std::vector<float> clip;
    juce::SpinLock clipLock;
    std::atomic<int> clipLength { 0 };

    std::vector<float> recBuf;
    std::atomic<int> recPos { 0 };
    std::atomic<bool> recording { false }, preview { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoirDropProcessor)
};
