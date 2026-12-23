#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static constexpr float kPi = 3.14159265358979323846f;

KraziAudioProcessor::KraziAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KraziAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Core routing
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("activeMod", "Active Module", 0, 3, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("htOn",      "Halftime ON",   true));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("gOn",       "Granular ON",   false));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("shOn",      "Shaper ON",     false));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("scOn",      "Sidechain ON",  false));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("bypass",    "Bypass", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("outputDb",  "Output (dB)", -12.0f, 6.0f, 0.0f));

    // Module 01: Halftime
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htRatio",     "HT Speed Ratio", 0.25f, 0.67f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htLoopBeats", "HT Loop Beats",  0.25f, 32.0f, 4.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htSmooth",    "HT Smooth",      0.0f,  1.0f,  0.14f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htMix",       "HT Mix",         0.0f,  1.0f,  1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htSubKeep",   "HT Keep Sub Hz", 20.0f, 300.0f,20.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("htBand",      "HT Band",        0, 3, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("htDir",       "HT Direction",   0, 1, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htTransient", "HT Transient",   0.0f, 1.0f, 0.35f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("htPitchOff",  "HT Pitch Offset",-12.0f, 12.0f, 0.0f));

    // Module 02: Granular
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gSizeMs",   "GR Size ms",  25.0f, 450.0f, 170.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gDensity",  "GR Density",   2.0f,  28.0f,  12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gPitch",    "GR Pitch st", -12.0f, 24.0f,  12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gSpray",    "GR Spray",     0.0f,  1.0f,   0.42f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gReverse",  "GR Reverse",   0.0f,  1.0f,   0.25f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gMix",      "GR Mix",       0.0f,  1.0f,   0.68f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gSpread",   "GR Spread",    0.0f,  1.0f,   0.65f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gPosition", "GR Position",  0.0f,  1.0f,   0.85f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("gShape",    "GR Shape",     0, 3, 1));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("gFreeze",   "GR Freeze",    false));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("gPlayMode", "GR Play Mode", 0, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gRndPitch", "GR Rnd Pitch", 0.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gRndSize",  "GR Rnd Size",  0.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gRndPan",   "GR Rnd Pan",   0.0f, 1.0f, 0.35f));

    // Module 03: Shaper
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("shTarget",   "SH Target",   0, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("shRateMode", "SH Rate Mode",0, 1, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shRate",     "SH Beats",    0.5f, 4.0f, 2.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shHz",       "SH Free Hz",  0.1f, 12.0f,2.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("shShape",    "SH Shape",    0, 4, 3));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shDepth",    "SH Depth",    0.0f, 1.0f, 0.85f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shSmooth",   "SH Smooth",   0.0f, 1.0f, 0.18f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shPhase",    "SH Phase",    0.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("shMix",      "SH Mix",      0.0f, 1.0f, 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("shPolarity", "SH Polarity", 0, 1, 0));

    // Module 04: Sidechain
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scRate",      "SC Beats",     0.5f, 4.0f, 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("scBand",      "SC Band",      0, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("scShape",     "SC Shape",     0, 4, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scDepth",     "SC Depth",     0.0f, 1.0f, 0.88f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scLength",    "SC Length",    0.15f,1.0f, 0.65f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scSmooth",    "SC Smooth",    0.0f, 1.0f, 0.16f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scMix",       "SC Mix",       0.0f, 1.0f, 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>   ("scTrig",      "SC Trigger",   0, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scSplitHz",   "SC Split Hz",  60.0f, 400.0f, 180.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scAttackMs",  "SC Attack ms", 1.0f,  50.0f,  8.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scReleaseMs", "SC Release ms",40.0f, 600.0f, 180.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("scThreshDb",  "SC Thresh dB", -36.0f,0.0f,  -18.0f));

    return { p.begin(), p.end() };
}

void KraziAudioProcessor::setParamNormalized (const juce::String& paramId, float value)
{
    if (auto* param = apvts.getParameter (paramId))
    {
        auto range = param->getNormalisableRange();
        param->setValueNotifyingHost (range.convertTo0to1 (value));
    }
}

bool KraziAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::stereo()) return false;
    if (mainIn != mainOut) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::stereo() && sc != juce::AudioChannelSet::mono())
            return false;
    }
    return true;
}

void KraziAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSr = sampleRate > 8000.0 ? sampleRate : 44100.0;
    maxBuf = static_cast<int> (currentSr * kMaxBufSeconds);
    htRingL.assign (static_cast<size_t> (maxBuf), 0.0f);
    htRingR.assign (static_cast<size_t> (maxBuf), 0.0f);
    gRingL.assign  (static_cast<size_t> (maxBuf), 0.0f);
    gRingR.assign  (static_cast<size_t> (maxBuf), 0.0f);
    htWriteIdx = 0;
    gWriteIdx = 0;
    readPos = 0.0;
    samplesInCycle = 0;
    grainSpawnCounter = 0;
    shPhase = 0.0;
    scPhase = 0.0;
    scEnvFollow = 0.0f;
    htEnvFast = 0.0f;
    htEnvSlow = 0.0f;
    htSubLpL = 0.0f; htSubLpR = 0.0f;
    shLpL = 0.0f; shLpR = 0.0f;
    scLpL = 0.0f; scLpR = 0.0f;
    for (auto& g : grains) g.active = false;
    setLatencySamples (0);
}

void KraziAudioProcessor::releaseResources()
{
    htRingL.clear();
    htRingR.clear();
    gRingL.clear();
    gRingR.clear();
}

float KraziAudioProcessor::readBufLinear (const std::vector<float>& buf, double pos) const
{
    const int n = static_cast<int> (buf.size());
    if (n <= 0) return 0.0f;
    double wrapped = std::fmod (pos, static_cast<double> (n));
    if (wrapped < 0.0) wrapped += static_cast<double> (n);
    const int i0 = static_cast<int> (wrapped);
    const int i1 = (i0 + 1) % n;
    const float frac = static_cast<float> (wrapped - i0);
    return buf[static_cast<size_t> (i0)] * (1.0f - frac) + buf[static_cast<size_t> (i1)] * frac;
}

float KraziAudioProcessor::softClip (float x) const
{
    const float ax = std::abs (x);
    if (ax <= 0.85f) return x;
    const float s = x >= 0.0f ? 1.0f : -1.0f;
    return s * (0.85f + 0.15f * std::tanh ((ax - 0.85f) / 0.15f));
}

void KraziAudioProcessor::spawnGrain (double sr, float sizeMs, float pitchSt, float spray, float revProb,
                                      float posNorm, float spread, int playMode,
                                      float rndPitch, float rndSize, float rndPan)
{
    Grain* slot = nullptr;
    for (auto& g : grains) { if (! g.active) { slot = &g; break; } }
    if (! slot) return;

    const double spanSec = 0.45; // Tight real-time window so beats don't lag noticeably
    const float sizeScale = 1.0f + (rng.nextFloat() * 2.0f - 1.0f) * rndSize * 0.5f;
    const int gLen = juce::jmax (128, static_cast<int> ((sizeMs / 1000.0f) * sr * sizeScale));
    const int baseOff = static_cast<int> ((1.0f - posNorm) * sr * spanSec) + static_cast<int> (sr * 0.004);
    const int scatter = static_cast<int> ((rng.nextFloat() * 2.0f - 1.0f) * sr * 0.14 * spray);
    const int offset = juce::jlimit (static_cast<int> (sr * 0.003), static_cast<int> (sr * spanSec), baseOff + scatter);

    const bool isPP = (playMode == 2);
    const bool rev = (playMode == 1) ? true : isPP ? false : (rng.nextFloat() < revProb);
    const float rndSemi = (rng.nextFloat() * 2.0f - 1.0f) * 12.0f * rndPitch;
    const double rate = std::pow (2.0, static_cast<double> (pitchSt + rndSemi) / 12.0);

    double startPos = static_cast<double> (gWriteIdx - offset);
    if (startPos < 0.0) startPos += static_cast<double> (maxBuf);

    slot->active = true;
    slot->pos = startPos;
    slot->inc = rev ? -rate : rate;
    slot->age = 0;
    slot->len = gLen;
    slot->rev = rev;
    slot->pingpong = isPP;
    const float pj = (rng.nextFloat() * 2.0f - 1.0f) * 0.5f * juce::jmax (spread, rndPan);
    slot->pan = juce::jlimit (0.0f, 1.0f, 0.5f + pj);
}

float KraziAudioProcessor::evalShaperWave (float ph, int shapeIdx) const
{
    const float p = ph - std::floor (ph);
    switch (shapeIdx)
    {
        case 0: return 0.5f + 0.5f * std::sin (p * 2.0f * kPi); // SINE
        case 1: return p;                                       // RAMP
        case 2: return 1.0f - p;                                // SAW
        case 3: return (p < 0.25f || (p >= 0.5f && p < 0.75f)) ? 1.0f : 0.08f; // GATE
        default: return 1.0f - std::pow (1.0f - p, 2.2f);       // PUMP
    }
}

float KraziAudioProcessor::evalSidechainCurve (float ph, float length, float smooth, int shapeIdx) const
{
    const float p = juce::jlimit (0.0f, 1.0f, ph);
    const float len = juce::jlimit (0.15f, 1.0f, length);
    const float atk = 0.008f + smooth * 0.03f;
    if (p < atk) return 1.0f - (p / atk);
    if (p >= len) return 1.0f;
    const float relP = juce::jlimit (0.0f, 1.0f, (p - atk) / juce::jmax (0.05f, len - atk));
    switch (shapeIdx)
    {
        case 1: return std::pow (relP, 0.55f); // TIGHT
        case 2: return std::pow (relP, 2.2f);  // WIDE
        case 3: return relP;                   // SNAP
        case 4: return 0.5f - 0.5f * std::cos (kPi * juce::jmin (1.0f, relP * 1.15f)); // SUB
        default: return 1.0f - std::pow (1.0f - relP, 2.1f); // CLASSIC
    }
}

void KraziAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto mainBuf = getBusBuffer (buffer, false, 0);
    const int numSamples = mainBuf.getNumSamples();
    if (numSamples <= 0 || maxBuf <= 0) return;

    const bool bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypassed) return;

    // Live DAW tempo & PPQ transport sync from FL Studio AudioPlayHead (zero drift!)
    double bpm = 124.0;
    double hostPpq = 0.0;
    bool hasHostPpq = false;
    bool isHostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                if (*hostBpm > 20.0 && *hostBpm < 300.0) bpm = *hostBpm;
            isHostPlaying = pos->getIsPlaying();
            if (isHostPlaying)
            {
                if (auto ppq = pos->getPpqPosition())
                {
                    hostPpq = *ppq;
                    hasHostPpq = true;
                }
            }
        }
    }
    liveBpm.store (static_cast<float> (bpm), std::memory_order_relaxed);
    livePlaying.store (isHostPlaying, std::memory_order_relaxed);
    if (hasHostPpq)
        livePpq.store (static_cast<float> (hostPpq), std::memory_order_relaxed);

    const bool htOn = apvts.getRawParameterValue ("htOn")->load() > 0.5f;
    const bool gOn  = apvts.getRawParameterValue ("gOn")->load()  > 0.5f;
    const bool shOn = apvts.getRawParameterValue ("shOn")->load() > 0.5f;
    const bool scOn = apvts.getRawParameterValue ("scOn")->load() > 0.5f;
    const float outGain = std::pow (10.0f, apvts.getRawParameterValue ("outputDb")->load() / 20.0f);

    auto* left  = mainBuf.getWritePointer (0);
    auto* right = mainBuf.getNumChannels() > 1 ? mainBuf.getWritePointer (1) : left;

    // Real FL Studio External Sidechain bus buffer (when routed in Mixer)
    const bool hasExtBus = getBusCount (true) > 1 && getBus (true, 1)->isEnabled();
    juce::AudioBuffer<float> scBuf;
    const float* scL = nullptr;
    const float* scR = nullptr;
    if (hasExtBus)
    {
        scBuf = getBusBuffer (buffer, true, 1);
        if (scBuf.getNumChannels() > 0) scL = scBuf.getReadPointer (0);
        if (scBuf.getNumChannels() > 1) scR = scBuf.getReadPointer (1);
    }

    // Load parameters once per block
    const float htRatio     = apvts.getRawParameterValue ("htRatio")->load();
    const float htLoopBeats = apvts.getRawParameterValue ("htLoopBeats")->load();
    const float htSmooth    = apvts.getRawParameterValue ("htSmooth")->load();
    const float htMix       = apvts.getRawParameterValue ("htMix")->load();
    const float htSubKeep   = apvts.getRawParameterValue ("htSubKeep")->load();
    const int   htDir       = static_cast<int> (apvts.getRawParameterValue ("htDir")->load());
    const float htTrans     = apvts.getRawParameterValue ("htTransient")->load();
    const float htPitchOff  = apvts.getRawParameterValue ("htPitchOff")->load();

    const float gSizeMs   = apvts.getRawParameterValue ("gSizeMs")->load();
    const float gDensity  = apvts.getRawParameterValue ("gDensity")->load();
    const float gPitch    = apvts.getRawParameterValue ("gPitch")->load();
    const float gSpray    = apvts.getRawParameterValue ("gSpray")->load();
    const float gReverse  = apvts.getRawParameterValue ("gReverse")->load();
    const float gMix      = apvts.getRawParameterValue ("gMix")->load();
    const float gSpread   = apvts.getRawParameterValue ("gSpread")->load();
    const float gPos      = apvts.getRawParameterValue ("gPosition")->load();
    const int   gShape    = static_cast<int> (apvts.getRawParameterValue ("gShape")->load());
    const bool  gFreeze   = apvts.getRawParameterValue ("gFreeze")->load() > 0.5f;
    const int   gPlayMode = static_cast<int> (apvts.getRawParameterValue ("gPlayMode")->load());
    const float gRndPitch = apvts.getRawParameterValue ("gRndPitch")->load();
    const float gRndSize  = apvts.getRawParameterValue ("gRndSize")->load();
    const float gRndPan   = apvts.getRawParameterValue ("gRndPan")->load();

    const int   shTarget   = static_cast<int> (apvts.getRawParameterValue ("shTarget")->load());
    const int   shRateMode = static_cast<int> (apvts.getRawParameterValue ("shRateMode")->load());
    const float shRate     = apvts.getRawParameterValue ("shRate")->load();
    const float shHz       = apvts.getRawParameterValue ("shHz")->load();
    const int   shShape    = static_cast<int> (apvts.getRawParameterValue ("shShape")->load());
    const float shDepth    = apvts.getRawParameterValue ("shDepth")->load();
    const float shSmooth   = apvts.getRawParameterValue ("shSmooth")->load();
    const float shPhaseOff = apvts.getRawParameterValue ("shPhase")->load();
    const float shMix      = apvts.getRawParameterValue ("shMix")->load();
    const bool  shBi       = apvts.getRawParameterValue ("shPolarity")->load() > 0.5f;

    const float scRate     = apvts.getRawParameterValue ("scRate")->load();
    const int   scBand     = static_cast<int> (apvts.getRawParameterValue ("scBand")->load());
    const int   scShape    = static_cast<int> (apvts.getRawParameterValue ("scShape")->load());
    const float scDepth    = apvts.getRawParameterValue ("scDepth")->load();
    const float scLength   = apvts.getRawParameterValue ("scLength")->load();
    const float scSmooth   = apvts.getRawParameterValue ("scSmooth")->load();
    const float scMix      = apvts.getRawParameterValue ("scMix")->load();
    const int   scTrig     = static_cast<int> (apvts.getRawParameterValue ("scTrig")->load());
    const float scSplitHz  = apvts.getRawParameterValue ("scSplitHz")->load();
    const float scAtkMs    = apvts.getRawParameterValue ("scAttackMs")->load();
    const float scRelMs    = apvts.getRawParameterValue ("scReleaseMs")->load();
    const float scThrDb    = apvts.getRawParameterValue ("scThreshDb")->load();

    const int htLoopSamples = juce::jmax (512, static_cast<int> ((60.0 / bpm) * htLoopBeats * currentSr));
    const int htFadeSamples = juce::jmax (64, static_cast<int> ((0.005f + htSmooth * 0.045f) * currentSr));
    const float subCoef = 1.0f - std::exp (-2.0f * kPi * htSubKeep / static_cast<float> (currentSr));
    const float scSplitCoef = 1.0f - std::exp (-2.0f * kPi * scSplitHz / static_cast<float> (currentSr));

    const double beatsPerSample = bpm / (60.0 * currentSr);

    float blockPeakL = 0.0f, blockPeakR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float oL = left[i];
        float oR = right[i];
        const double curPpq = hasHostPpq ? (hostPpq + static_cast<double> (i) * beatsPerSample) : 0.0;

        // 1. HALFTIME (series, dedicated ring buffer, zero-drift beat reset)
        if (htOn)
        {
            const float inL = oL, inR = oR;
            htRingL[static_cast<size_t> (htWriteIdx)] = inL;
            htRingR[static_cast<size_t> (htWriteIdx)] = inR;

            if (samplesInCycle >= htLoopSamples)
            {
                samplesInCycle = 0;
                readPos = static_cast<double> (htWriteIdx);
            }
            const float wL = readBufLinear (htRingL, readPos);
            const float wR = readBufLinear (htRingR, readPos);

            float env = 1.0f;
            if (samplesInCycle < htFadeSamples)
                env = static_cast<float> (samplesInCycle) / static_cast<float> (htFadeSamples);
            else if (samplesInCycle > htLoopSamples - htFadeSamples)
                env = static_cast<float> (htLoopSamples - samplesInCycle) / static_cast<float> (htFadeSamples);

            float subL = 0.0f, subR = 0.0f;
            if (htSubKeep > 24.0f)
            {
                htSubLpL += subCoef * (inL - htSubLpL);
                htSubLpR += subCoef * (inR - htSubLpR);
                subL = htSubLpL; subR = htSubLpR;
            }

            const float pk = juce::jmax (std::abs (inL), std::abs (inR));
            htEnvFast = pk > htEnvFast ? htEnvFast + 0.12f * (pk - htEnvFast) : htEnvFast * 0.992f;
            htEnvSlow += 0.002f * (pk - htEnvSlow);
            const float transBoost = juce::jlimit (0.0f, 1.0f, (htEnvFast - htEnvSlow) * 6.0f) * htTrans;

            oL = subL + inL * transBoost * 0.5f + inL * (1.0f - htMix) + (wL * env) * htMix;
            oR = subR + inR * transBoost * 0.5f + inR * (1.0f - htMix) + (wR * env) * htMix;

            const double rate = static_cast<double> (htRatio) * std::pow (2.0, static_cast<double> (htPitchOff) / 12.0);
            readPos = std::fmod (readPos + (htDir == 1 ? -rate : rate) + maxBuf, maxBuf);
            samplesInCycle++;
            htWriteIdx = (htWriteIdx + 1) % maxBuf;
        }
        else
        {
            // Keep Halftime buffer warm with dry audio to prevent clicks/jumps on toggle ON
            htRingL[static_cast<size_t> (htWriteIdx)] = oL;
            htRingR[static_cast<size_t> (htWriteIdx)] = oR;
            htWriteIdx = (htWriteIdx + 1) % maxBuf;
            samplesInCycle = 0;
            readPos = static_cast<double> (htWriteIdx);
        }

        // 2. GRANULAR (series, dedicated tight ring buffer)
        if (gOn)
        {
            const float inL = oL, inR = oR;
            if (! gFreeze)
            {
                gRingL[static_cast<size_t> (gWriteIdx)] = inL;
                gRingR[static_cast<size_t> (gWriteIdx)] = inR;
                gWriteIdx = (gWriteIdx + 1) % maxBuf;
            }

            const int spawnInt = juce::jmax (128, static_cast<int> (currentSr / juce::jmax (1.0f, gDensity)));
            if (++grainSpawnCounter >= spawnInt)
            {
                grainSpawnCounter = 0;
                spawnGrain (currentSr, gSizeMs, gPitch, gSpray, gReverse, gPos, gSpread, gPlayMode, gRndPitch, gRndSize, gRndPan);
            }

            float sumL = 0.0f, sumR = 0.0f;
            int activeCount = 0;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                activeCount++;
                const float ph = static_cast<float> (g.age) / static_cast<float> (juce::jmax (1, g.len));
                float win = 1.0f;
                if (gShape == 0)      win = std::sin (kPi * ph);
                else if (gShape == 2) win = ph < 0.5f ? (ph * 2.0f) : (2.0f - ph * 2.0f);
                else if (gShape == 3) win = (ph < 0.04f) ? (ph / 0.04f) : (ph > 0.96f ? (1.0f - ph) / 0.04f : 1.0f);
                else                  win = 0.5f - 0.5f * std::cos (2.0f * kPi * ph);

                const float sL = readBufLinear (gRingL, g.pos) * win;
                const float sR = readBufLinear (gRingR, g.pos) * win;
                sumL += sL * (1.0f - g.pan * gSpread * 0.8f);
                sumR += sR * (1.0f - (1.0f - g.pan) * gSpread * 0.8f);

                if (g.pingpong && g.age == g.len / 2) g.inc = -g.inc;
                g.pos += g.inc;
                if (++g.age >= g.len) g.active = false;
            }
            const float norm = activeCount > 0 ? (1.0f / std::sqrt (static_cast<float> (activeCount))) : 0.0f;
            oL = inL * (1.0f - gMix) + (sumL * norm) * gMix;
            oR = inR * (1.0f - gMix) + (sumR * norm) * gMix;
        }
        else
        {
            gRingL[static_cast<size_t> (gWriteIdx)] = oL;
            gRingR[static_cast<size_t> (gWriteIdx)] = oR;
            gWriteIdx = (gWriteIdx + 1) % maxBuf;
        }

        // 3. SHAPER (series, 0-sample latency, PPQ beat-locked in Sync mode)
        if (shOn)
        {
            const float inL = oL, inR = oR;
            if (shRateMode == 0 && hasHostPpq)
            {
                shPhase = std::fmod (curPpq / juce::jmax (0.125, static_cast<double> (shRate)), 1.0);
                if (shPhase < 0.0) shPhase += 1.0;
            }
            else
            {
                const double cyc = shRateMode == 1
                    ? juce::jmax (256.0, currentSr / juce::jmax (0.1f, shHz))
                    : juce::jmax (256.0, (60.0 / bpm) * shRate * currentSr);
                shPhase = std::fmod (shPhase + 1.0 / cyc, 1.0);
            }

            const float raw = evalShaperWave (static_cast<float> (shPhase) + shPhaseOff, shShape);
            const float a = 1.0f - juce::jmin (0.992f, 0.72f + shSmooth * 0.27f);
            shSmoothVal += a * (raw - shSmoothVal);

            float wL = inL, wR = inR;
            if (shTarget == 0)
            {
                const float g = shBi
                    ? juce::jlimit (0.0f, 1.25f, 1.0f + (shSmoothVal * 2.0f - 1.0f) * shDepth * 0.5f)
                    : 1.0f - shDepth * (1.0f - shSmoothVal);
                wL = inL * g; wR = inR * g;
            }
            else if (shTarget == 1)
            {
                const float norm = shBi
                    ? juce::jlimit (0.0f, 1.0f, 0.5f + (shSmoothVal * 2.0f - 1.0f) * shDepth * 0.5f)
                    : juce::jlimit (0.0f, 1.0f, 1.0f - shDepth * (1.0f - shSmoothVal));
                const float fc = 180.0f * std::pow (15000.0f / 180.0f, norm);
                const float af = 1.0f - std::exp (-2.0f * kPi * juce::jmin (fc, static_cast<float> (currentSr) * 0.42f) / static_cast<float> (currentSr));
                shLpL += af * (inL - shLpL);
                shLpR += af * (inR - shLpR);
                wL = shLpL; wR = shLpR;
            }
            else
            {
                const float pan = shBi ? (shSmoothVal * 2.0f - 1.0f) * shDepth : shSmoothVal * shDepth;
                wL = inL * juce::jmin (1.0f, 1.0f - pan);
                wR = inR * juce::jmin (1.0f, 1.0f + pan);
            }
            oL = inL * (1.0f - shMix) + wL * shMix;
            oR = inR * (1.0f - shMix) + wR * shMix;
        }

        // 4. SIDECHAIN (series, 0-sample latency, PPQ beat-locked in Sync mode)
        if (scOn)
        {
            const float inL = oL, inR = oR;
            float targetGain = 1.0f;
            if (scTrig == 2) // EXT SC real FL Studio bus
            {
                const float sL = scL ? scL[i] : inL;
                const float sR = scR ? scR[i] : (scL ? scL[i] : inR);
                const float inp = juce::jmax (std::abs (sL), std::abs (sR));
                const float atkC = std::exp (-1.0f / juce::jmax (1.0f, (scAtkMs / 1000.0f) * static_cast<float> (currentSr)));
                const float relC = std::exp (-1.0f / juce::jmax (1.0f, (scRelMs / 1000.0f) * static_cast<float> (currentSr)));
                scEnvFollow = inp > scEnvFollow ? (atkC * scEnvFollow + (1.0f - atkC) * inp) : (relC * scEnvFollow + (1.0f - relC) * inp);
                const float thrLin = std::pow (10.0f, scThrDb / 20.0f);
                const float over = scEnvFollow > thrLin ? juce::jmin (1.0f, (scEnvFollow - thrLin) / juce::jmax (0.05f, 1.0f - thrLin)) : 0.0f;
                targetGain = 1.0f - scDepth * over;
            }
            else
            {
                if (hasHostPpq)
                {
                    scPhase = std::fmod (curPpq / juce::jmax (0.125, static_cast<double> (scRate)), 1.0);
                    if (scPhase < 0.0) scPhase += 1.0;
                }
                else
                {
                    const double cyc = juce::jmax (256.0, (60.0 / bpm) * scRate * currentSr);
                    scPhase = std::fmod (scPhase + 1.0 / cyc, 1.0);
                }
                const float rawDuck = evalSidechainCurve (static_cast<float> (scPhase), scLength, scSmooth, scShape);
                const float a = 1.0f - juce::jmin (0.992f, 0.72f + scSmooth * 0.27f);
                scSmoothGain += a * (rawDuck - scSmoothGain);
                targetGain = 1.0f - scDepth * (1.0f - scSmoothGain);
            }

            float wL = inL, wR = inR;
            if (scBand == 0)
            {
                wL = inL * targetGain;
                wR = inR * targetGain;
            }
            else
            {
                scLpL += scSplitCoef * (inL - scLpL);
                scLpR += scSplitCoef * (inR - scLpR);
                const float hiL = inL - scLpL;
                const float hiR = inR - scLpR;
                wL = (scBand == 1) ? (scLpL * targetGain + hiL) : (scLpL + hiL * targetGain);
                wR = (scBand == 1) ? (scLpR * targetGain + hiR) : (scLpR + hiR * targetGain);
            }
            oL = inL * (1.0f - scMix) + wL * scMix;
            oR = inR * (1.0f - scMix) + wR * scMix;
        }

        // Master gain + transparent soft-clip limiter safety ceiling
        const float fL = softClip (oL * outGain);
        const float fR = softClip (oR * outGain);
        left[i]  = fL;
        right[i] = fR;

        // Lock-free visual telemetry (waveform + peak meters)
        const float aL = std::abs (fL);
        const float aR = std::abs (fR);
        if (aL > blockPeakL) blockPeakL = aL;
        if (aR > blockPeakR) blockPeakR = aR;
        if (++scopeDecimCounter >= 180)
        {
            scopeDecimCounter = 0;
            const int wp = scopeWritePos.load (std::memory_order_relaxed);
            scopeData[static_cast<size_t> (wp)].store (0.5f * (fL + fR), std::memory_order_relaxed);
            scopeWritePos.store ((wp + 1) % kScopeSize, std::memory_order_relaxed);
        }
    }
    livePeakL.store (juce::jmax (blockPeakL, livePeakL.load (std::memory_order_relaxed) * 0.78f), std::memory_order_relaxed);
    livePeakR.store (juce::jmax (blockPeakR, livePeakR.load (std::memory_order_relaxed) * 0.78f), std::memory_order_relaxed);
}

void KraziAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KraziAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* KraziAudioProcessor::createEditor()
{
    return new KraziAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KraziAudioProcessor();
}

juce::String KraziAudioProcessor::getLiveVisualSnapshot() const
{
    juce::String s;
    s.preallocateBytes (512);
    s << "{\"pL\":" << juce::String (livePeakL.load (std::memory_order_relaxed), 3)
      << ",\"pR\":" << juce::String (livePeakR.load (std::memory_order_relaxed), 3)
      << ",\"bpm\":" << juce::String (liveBpm.load (std::memory_order_relaxed), 1)
      << ",\"play\":" << (livePlaying.load (std::memory_order_relaxed) ? "1" : "0")
      << ",\"ppq\":" << juce::String (livePpq.load (std::memory_order_relaxed), 2)
      << ",\"w\":[";
    const int wp = scopeWritePos.load (std::memory_order_relaxed);
    for (int i = 0; i < kScopeSize; ++i)
    {
        if (i > 0) s << ",";
        const int idx = (wp + i) % kScopeSize;
        s << juce::String (scopeData[static_cast<size_t> (idx)].load (std::memory_order_relaxed), 3);
    }
    s << "]}";
    return s;
}
