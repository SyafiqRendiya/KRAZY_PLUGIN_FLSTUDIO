#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class KraziAudioProcessor : public juce::AudioProcessor
{
public:
    KraziAudioProcessor();
    ~KraziAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Thread-safe parameter update helper called from WebView2 UI
    void setParamNormalized (const juce::String& paramId, float value);

    // Live lock-free visual telemetry for WebView2 UI (waveform, meters, BPM, transport)
    static constexpr int kScopeSize = 64;
    juce::String getLiveVisualSnapshot() const;

private:
    static constexpr int kMaxBufSeconds = 6;
    static constexpr int kMaxGrains = 16;

    struct Grain
    {
        bool active = false;
        double pos = 0.0;
        double inc = 1.0;
        int age = 0;
        int len = 4000;
        float pan = 0.5f;
        bool rev = false;
        bool pingpong = false;
    };

    double currentSr = 44100.0;
    int maxBuf = 44100 * kMaxBufSeconds;
    // Separate ring buffers so Halftime & Granular can run simultaneously in series without collision
    std::vector<float> htRingL, htRingR;
    int htWriteIdx = 0;
    std::vector<float> gRingL, gRingR;
    int gWriteIdx = 0;

    // Halftime state
    double readPos = 0.0;
    int samplesInCycle = 0;
    float htEnvFast = 0.0f, htEnvSlow = 0.0f;
    float htLpL = 0.0f, htLpR = 0.0f;
    float htSubLpL = 0.0f, htSubLpR = 0.0f;

    // Granular state
    std::array<Grain, kMaxGrains> grains;
    int grainSpawnCounter = 0;
    juce::Random rng;
    void spawnGrain (double sr, float sizeMs, float pitchSt, float spray, float revProb,
                     float posNorm, float spread, int playMode, float rndPitch, float rndSize, float rndPan);

    // Shaper state
    double shPhase = 0.0;
    float shSmoothVal = 1.0f;
    float shLpL = 0.0f, shLpR = 0.0f;
    float evalShaperWave (float ph, int shapeIdx) const;

    // Sidechain state
    double scPhase = 0.0;
    float scSmoothGain = 1.0f;
    float scEnvFollow = 0.0f;
    float scLpL = 0.0f, scLpR = 0.0f;
    float evalSidechainCurve (float ph, float length, float smooth, int shapeIdx) const;

    float readBufLinear (const std::vector<float>& buf, double pos) const;
    float softClip (float x) const;

    std::array<std::atomic<float>, kScopeSize> scopeData {};
    std::atomic<int>   scopeWritePos { 0 };
    int scopeDecimCounter = 0;
    std::atomic<float> livePeakL { 0.0f };
    std::atomic<float> livePeakR { 0.0f };
    std::atomic<float> liveBpm { 124.0f };
    std::atomic<bool>  livePlaying { false };
    std::atomic<float> livePpq { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KraziAudioProcessor)
};
