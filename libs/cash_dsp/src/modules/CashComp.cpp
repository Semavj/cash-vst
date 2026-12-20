#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashComp::parameterLayout() const
{
    static const char* modes[] = { "Opto", "FET", "VCA", "Multiband" };
    static const char* fetRatios[] = { "4:1", "8:1", "12:1", "20:1", "ALL" };
    static const char* detectors[] = { "Peak", "RMS" };
    return {
        { "mode", "Mode", ParamType::Choice, 0.0f, 3.0f, 0.0f, 1.0f, "", modes, 4 },
        { "threshold", "Peak Reduction", ParamType::Float, -48.0f, 0.0f, -18.0f, 0.1f, "dB" },
        { "ratio", "Ratio", ParamType::Float, 1.0f, 20.0f, 3.0f, 0.1f, ":1" },
        { "fetRatio", "FET Ratio", ParamType::Choice, 0.0f, 4.0f, 0.0f, 1.0f, "", fetRatios, 5 },
        { "attack", "Attack", ParamType::Float, 0.05f, 80.0f, 12.0f, 0.01f, "ms" },
        { "release", "Release", ParamType::Float, 20.0f, 1200.0f, 180.0f, 1.0f, "ms" },
        { "knee", "Knee", ParamType::Float, 0.0f, 18.0f, 6.0f, 0.1f, "dB" },
        { "makeup", "Gain", ParamType::Float, 0.0f, 24.0f, 0.0f, 0.1f, "dB" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 1.0f, 0.01f, "" },
        { "lowThresh", "Low Thr", ParamType::Float, -48.0f, 0.0f, -20.0f, 0.1f, "dB" },
        { "midThresh", "Mid Thr", ParamType::Float, -48.0f, 0.0f, -18.0f, 0.1f, "dB" },
        { "highThresh", "High Thr", ParamType::Float, -48.0f, 0.0f, -16.0f, 0.1f, "dB" },
        { "input", "Input", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "scHpf", "SC HPF", ParamType::Float, 20.0f, 400.0f, 20.0f, 1.0f, "Hz" },
        { "link", "Stereo Link", ParamType::Float, 0.0f, 1.0f, 1.0f, 0.01f, "" },
        { "hold", "Hold", ParamType::Float, 0.0f, 200.0f, 0.0f, 1.0f, "ms" },
        { "detector", "Detector", ParamType::Choice, 0.0f, 1.0f, 0.0f, 1.0f, "", detectors, 2 },
        { "xoverLow", "Low Xover", ParamType::Float, 80.0f, 400.0f, 180.0f, 1.0f, "Hz" },
        { "xoverHigh", "High Xover", ParamType::Float, 1200.0f, 6000.0f, 2500.0f, 1.0f, "Hz" },
    };
}

void CashComp::prepareImpl()
{
    env.prepare (sampleRate, param ("attack"), param ("release"));
    for (auto& e : bandEnv)
        e.prepare (sampleRate, 8.0f, 120.0f);
    makeupSmooth.prepare (sampleRate, 20.0f, dsp::dbToGain (param ("makeup")));
    threshSmooth.prepare (sampleRate, 12.0f, param ("threshold"));
    ratioSmooth.prepare (sampleRate, 12.0f, param ("ratio"));
    mixSmooth.prepare (sampleRate, 12.0f, param ("mix"));
    for (auto& d : dc)
        d.prepare (sampleRate);
    dirty = true;
    updateCrossover();
}

void CashComp::resetImpl()
{
    env.reset();
    for (auto& e : bandEnv)
        e.reset();
    makeupSmooth.snap (dsp::dbToGain (param ("makeup")));
    threshSmooth.snap (param ("threshold"));
    ratioSmooth.snap (param ("ratio"));
    mixSmooth.snap (param ("mix"));
    lastGr = 0.0f;
    opticalMemory = 0.0f;
    rmsState = 0.0f;
    holdLeft = 0;
    heldGain = 1.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        scHp[ch].reset();
        lowLp[ch].reset();
        highHp[ch].reset();
        midHp[ch].reset();
        midLp[ch].reset();
        splitLow[ch].reset();
        splitMidHp[ch].reset();
        splitMidLp[ch].reset();
        splitHigh[ch].reset();
        dc[ch].reset();
    }
}

void CashComp::onParameterChanged (int, float)
{
    dirty = true;
}

void CashComp::updateCrossover()
{
    const float lowX = param ("xoverLow");
    const float highX = std::max (param ("xoverHigh"), lowX + 200.0f);
    for (int ch = 0; ch < 2; ++ch)
    {
        lowLp[ch].setLowpass (sampleRate, lowX, 0.707f);
        midHp[ch].setHighpass (sampleRate, lowX, 0.707f);
        midLp[ch].setLowpass (sampleRate, highX, 0.707f);
        highHp[ch].setHighpass (sampleRate, highX, 0.707f);
        splitLow[ch].setLowpass (sampleRate, lowX, 0.707f);
        splitMidHp[ch].setHighpass (sampleRate, lowX, 0.707f);
        splitMidLp[ch].setLowpass (sampleRate, highX, 0.707f);
        splitHigh[ch].setHighpass (sampleRate, highX, 0.707f);
        scHp[ch].setHighpass (sampleRate, param ("scHpf"), 0.707f);
    }
    dirty = false;
}

float CashComp::computeGain (float envLin, float thresholdDb, float ratio, float kneeDb) const noexcept
{
    const float envDb = dsp::gainToDb (envLin);
    const float over = envDb - thresholdDb;
    float grDb = 0.0f;
    if (kneeDb > 0.1f && std::abs (over) < kneeDb * 0.5f)
    {
        const float x = over + kneeDb * 0.5f;
        grDb = (1.0f - 1.0f / std::max (ratio, 1.0f)) * (x * x) / (2.0f * kneeDb);
    }
    else if (over > 0.0f)
    {
        grDb = over * (1.0f - 1.0f / std::max (ratio, 1.0f));
    }
    return dsp::dbToGain (-std::max (0.0f, grDb));
}

void CashComp::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateCrossover();

    const int mode = static_cast<int> (param ("mode") + 0.5f);
    float attack = param ("attack");
    float release = param ("release");
    float ratio = param ("ratio");
    bool allButtons = false;
    if (mode == 0)
    {
        attack = std::max (attack, 10.0f);
        release = std::max (release, 180.0f + opticalMemory * 400.0f);
        ratio = juce::jlimit (2.0f, 4.0f, ratio);
    }
    if (mode == 1)
    {
        static const float ratios[] = { 4.0f, 8.0f, 12.0f, 20.0f, 20.0f };
        const int idx = juce::jlimit (0, 4, static_cast<int> (param ("fetRatio") + 0.5f));
        ratio = ratios[idx];
        allButtons = idx == 4;
        attack = juce::jlimit (0.02f, 0.8f, attack);
        release = juce::jlimit (50.0f, 400.0f, release);
    }
    env.setTimes (sampleRate, attack, release);
    makeupSmooth.setTarget (dsp::dbToGain (param ("makeup")));
    threshSmooth.setTarget (param ("threshold"));
    ratioSmooth.setTarget (ratio);
    mixSmooth.setTarget (param ("mix"));

    auto& dry = scratch();
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();
    const float inGain = dsp::dbToGain (param ("input"));
    const float outGain = dsp::dbToGain (param ("output"));
    for (int ch = 0; ch < channels; ++ch)
    {
        dry.copyFrom (ch, 0, buffer, ch, 0, samples);
        dry.applyGain (ch, 0, samples, inGain);
    }

    const float knee = mode == 1 ? 1.5f : param ("knee");
    const bool rmsDetect = param ("detector") >= 0.5f;
    const float link = param ("link");
    const int holdSamples = static_cast<int> (param ("hold") * 0.001f * static_cast<float> (sampleRate));
    float maxGr = 0.0f;
    float bandGr[3] {};

    for (int i = 0; i < samples; ++i)
    {
        const float makeup = makeupSmooth.next();
        const float threshold = threshSmooth.next();
        const float liveRatio = ratioSmooth.next();
        const float mix = mixSmooth.next();

        if (mode == 3)
        {
            float band[3][2] {};
            float bandDet[3] {};
            for (int ch = 0; ch < channels; ++ch)
            {
                const int c = std::min (ch, 1);
                const float x = dry.getSample (ch, i);
                band[0][ch] = splitLow[c].process (x);
                band[1][ch] = splitMidLp[c].process (splitMidHp[c].process (x));
                band[2][ch] = splitHigh[c].process (x);
                bandDet[0] = std::max (bandDet[0], std::abs (band[0][ch]));
                bandDet[1] = std::max (bandDet[1], std::abs (band[1][ch]));
                bandDet[2] = std::max (bandDet[2], std::abs (band[2][ch]));
            }
            const float thr[3] = { param ("lowThresh"), param ("midThresh"), param ("highThresh") };
            float g[3];
            for (int b = 0; b < 3; ++b)
            {
                g[b] = computeGain (bandEnv[b].process (bandDet[b]), thr[b], std::max (liveRatio, 2.0f), knee);
                bandGr[b] = std::max (bandGr[b], -dsp::gainToDb (g[b]));
                maxGr = std::max (maxGr, bandGr[b]);
            }
            for (int ch = 0; ch < channels; ++ch)
            {
                const float wet = (band[0][ch] * g[0] + band[1][ch] * g[1] + band[2][ch] * g[2]) * makeup * outGain;
                const float x = dry.getSample (ch, i);
                buffer.setSample (ch, i, x * (1.0f - mix) + wet * mix);
            }
        }
        else
        {
            float peak = 0.0f;
            float sumSq = 0.0f;
            for (int ch = 0; ch < channels; ++ch)
            {
                const float raw = dry.getSample (ch, i);
                const float filtered = param ("scHpf") > 21.0f ? scHp[std::min (ch, 1)].process (raw) : raw;
                peak = std::max (peak, std::abs (filtered));
                sumSq += filtered * filtered;
            }
            float det = peak;
            if (rmsDetect)
            {
                rmsState = rmsState * 0.995f + (sumSq / static_cast<float> (std::max (1, channels))) * 0.005f;
                det = std::sqrt (std::max (rmsState, 0.0f));
            }
            const float linked = rmsDetect ? det : peak;
            det = peak * (1.0f - link) + linked * link;
            if (link >= 0.999f)
                det = linked;
            const float e = env.process (det);
            float g = computeGain (e, threshold, liveRatio, knee);
            if (g < heldGain)
            {
                heldGain = g;
                holdLeft = holdSamples;
            }
            else if (holdLeft > 0)
            {
                --holdLeft;
                g = heldGain;
            }
            else
            {
                heldGain = g;
            }
            if (mode == 0)
            {
                g = std::pow (g, 0.88f);
                opticalMemory = opticalMemory * 0.9995f + (1.0f - g) * 0.0005f;
            }
            maxGr = std::max (maxGr, -dsp::gainToDb (g));
            for (int ch = 0; ch < channels; ++ch)
            {
                float wet = dry.getSample (ch, i) * g * makeup * outGain;
                if (mode == 1)
                    wet = std::tanh (wet * (allButtons ? 1.35f : 1.08f));
                wet = dc[std::min (ch, 1)].process (wet);
                const float x = dry.getSample (ch, i);
                buffer.setSample (ch, i, x * (1.0f - mix) + wet * mix);
            }
        }
    }

    lastGr = maxGr;
    setGainReductionDb (lastGr);
    setTelemetryExtra (0, bandGr[0]);
    setTelemetryExtra (1, bandGr[1]);
    setTelemetryExtra (2, bandGr[2]);
    setTelemetryExtra (3, static_cast<float> (mode));
}

} // namespace cash
