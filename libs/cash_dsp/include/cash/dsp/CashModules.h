#pragma once

#include "cash/dsp/CashModule.h"

namespace cash
{

class CashGate final : public CashModule
{
public:
    const char* moduleId() const override { return "CashGate"; }
    const char* displayName() const override { return "Cash Gate"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::EnvelopeFollower env;
    dsp::Smoothed gainSmooth;
    dsp::Biquad toneL, toneR;
    dsp::Biquad scHpL, scHpR;
    float currentGain = 1.0f;
    int holdLeft = 0;
    bool gateOpen = true;
};

class CashEQ final : public CashModule
{
public:
    const char* moduleId() const override { return "CashEQ"; }
    const char* displayName() const override { return "Cash EQ"; }
    std::vector<ParamDesc> parameterLayout() const override;
    float magnitudeDb (float freqHz) const;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    void updateFilters();
    static constexpr int kBands = 7;
    dsp::Biquad hpf1[2], hpf2[2];
    dsp::Biquad lpf1[2], lpf2[2];
    dsp::Biquad bands[kBands][2];
    dsp::Biquad air[2];
    bool dirty = true;
};

class CashDeEss final : public CashModule
{
public:
    const char* moduleId() const override { return "CashDeEss"; }
    const char* displayName() const override { return "Cash DeEss"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::Biquad detect[2];
    dsp::Biquad splitHp[2];
    dsp::Biquad splitLp[2];
    dsp::EnvelopeFollower env;
    float lastGr = 0.0f;
    bool dirty = true;
    void updateFilters();
};

class CashComp final : public CashModule
{
public:
    const char* moduleId() const override { return "CashComp"; }
    const char* displayName() const override { return "Cash Comp"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::EnvelopeFollower env;
    dsp::EnvelopeFollower bandEnv[3];
    dsp::Biquad lowLp[2], highHp[2], midHp[2], midLp[2];
    dsp::Biquad splitLow[2], splitMidHp[2], splitMidLp[2], splitHigh[2];
    dsp::Smoothed makeupSmooth;
    dsp::Smoothed threshSmooth, ratioSmooth, mixSmooth;
    dsp::DcBlocker dc[2];
    dsp::Biquad scHp[2];
    float lastGr = 0.0f;
    float opticalMemory = 0.0f;
    float rmsState = 0.0f;
    int holdLeft = 0;
    float heldGain = 1.0f;
    bool dirty = true;
    void updateCrossover();
    float computeGain (float envLin, float thresholdDb, float ratio, float kneeDb) const noexcept;
};

class CashLevel final : public CashModule
{
public:
    const char* moduleId() const override { return "CashLevel"; }
    const char* displayName() const override { return "Cash Level"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::EnvelopeFollower env;
    dsp::EnvelopeFollower gateEnv;
    dsp::Smoothed gainSmooth;
    dsp::Biquad scHp[2];
    float lastGr = 0.0f;
    bool dirty = true;
};

class CashSat final : public CashModule
{
public:
    const char* moduleId() const override { return "CashSat"; }
    const char* displayName() const override { return "Cash Sat"; }
    std::vector<ParamDesc> parameterLayout() const override;
    int latencySamples() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    int osIndex = 1;
    dsp::Biquad tone[2];
    dsp::Biquad bodyShelf[2];
    dsp::Biquad airShelf[2];
    dsp::Biquad exciterHp[2];
    dsp::DelayLine dryDelay[2];
    float holdL = 0.0f, holdR = 0.0f;
    int holdCount = 0;
    bool dirty = true;
    dsp::DcBlocker dc[2];
};

class CashFlange final : public CashModule
{
public:
    const char* moduleId() const override { return "CashFlange"; }
    const char* displayName() const override { return "Cash Flange"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::DelayLine delayL, delayR;
    dsp::Biquad tone[2];
    float lfoPhase = 0.0f;
    bool dirty = true;
};

class CashDelay final : public CashModule
{
public:
    const char* moduleId() const override { return "CashDelay"; }
    const char* displayName() const override { return "Cash Delay"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::DelayLine delayL, delayR;
    dsp::Biquad hp[2], lp[2];
    dsp::Smoothed delaySmooth;
    dsp::EnvelopeFollower duckEnv;
    float modPhase = 0.0f;
    bool dirty = true;
    float currentDelaySamples = 0.0f;
    void updateFilters();
    float resolvedDelayMs() const noexcept;
};

class CashVerb final : public CashModule
{
public:
    const char* moduleId() const override { return "CashVerb"; }
    const char* displayName() const override { return "Cash Verb"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    static constexpr int kLines = 8;
    dsp::DelayLine lines[kLines];
    dsp::DelayLine predelay;
    dsp::Biquad damp[kLines];
    dsp::Biquad hp[2], lp[2];
    int lineLength[kLines] {};
    float feedback = 0.7f;
    float modPhase = 0.0f;
    bool dirty = true;
    void updateNetwork();
};

class CashDouble final : public CashModule
{
public:
    const char* moduleId() const override { return "CashDouble"; }
    const char* displayName() const override { return "Cash Double"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::DelayLine delayL, delayR;
    dsp::Biquad tone[2];
    float phaseA = 0.0f;
    float phaseB = 0.37f;
    float panPhase = 0.0f;
    bool dirty = true;
};

class CashBus final : public CashModule
{
public:
    const char* moduleId() const override { return "CashBus"; }
    const char* displayName() const override { return "Cash Bus"; }
    std::vector<ParamDesc> parameterLayout() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::EnvelopeFollower fetEnv;
    dsp::EnvelopeFollower optoEnv;
    dsp::Biquad scHp[2];
    float lastGr = 0.0f;
    bool dirty = true;
};

class CashLimit final : public CashModule
{
public:
    const char* moduleId() const override { return "CashLimit"; }
    const char* displayName() const override { return "Cash Limit"; }
    std::vector<ParamDesc> parameterLayout() const override;
    int latencySamples() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::DelayLine delayL, delayR;
    std::vector<float> peakWindow;
    int windowWrite = 0;
    int lookahead = 64;
    float gain = 1.0f;
    float lastGr = 0.0f;
};

class CashMaster final : public CashModule
{
public:
    const char* moduleId() const override { return "CashMaster"; }
    const char* displayName() const override { return "Cash Master"; }
    std::vector<ParamDesc> parameterLayout() const override;
    int latencySamples() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;
    void onParameterChanged (int index, float value) override;

private:
    dsp::Biquad lowShelf[2], midPeak[2], highShelf[2];
    dsp::Biquad lowLp[2], highHp[2];
    dsp::EnvelopeFollower glueEnv;
    dsp::EnvelopeFollower bandEnv[3];
    CashLimit limiter;
    bool dirty = true;
    void updateFilters();
};

class CashTune final : public CashModule
{
public:
    const char* moduleId() const override { return "CashTune"; }
    const char* displayName() const override { return "Cash Tune"; }
    std::vector<ParamDesc> parameterLayout() const override;
    int latencySamples() const override;

protected:
    void prepareImpl() override;
    void resetImpl() override;
    void processImpl (juce::AudioBuffer<float>& buffer) override;

private:
    std::vector<float> yinBuffer;
    std::vector<float> yinDiff;
    std::vector<float> history;
    int historyWrite = 0;
    int detectHop = 0;
    float detectedHz = 0.0f;
    float currentHz = 0.0f;
    float targetHz = 0.0f;
    float phase = 0.0f;
    dsp::DelayLine shiftDelay;
    float detectPitch (const float* data, int n);
    float quantizeHz (float hz) const;

public:
    float getDetectedHz() const noexcept { return detectedHz; }
    float getTargetHz() const noexcept { return targetHz; }
    float getCurrentHz() const noexcept { return currentHz; }
};

} // namespace cash
