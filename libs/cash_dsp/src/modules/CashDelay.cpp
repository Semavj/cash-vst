#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashDelay::parameterLayout() const
{
    static const char* notes[] = { "1/2", "1/4", "1/8", "1/16", "Slap 80ms", "Free" };
    return {
        { "note", "Note", ParamType::Choice, 0.0f, 5.0f, 1.0f, 1.0f, "", notes, 6 },
        { "timeMs", "Time", ParamType::Float, 20.0f, 2000.0f, 455.0f, 0.1f, "ms" },
        { "feedback", "Feedback", ParamType::Float, 0.0f, 0.92f, 0.28f, 0.01f, "" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 0.22f, 0.01f, "" },
        { "pingpong", "Ping Pong", ParamType::Bool, 0.0f, 1.0f, 0.0f, 1.0f, "" },
        { "hpf", "HPF", ParamType::Float, 40.0f, 800.0f, 160.0f, 1.0f, "Hz" },
        { "lpf", "LPF", ParamType::Float, 1500.0f, 16000.0f, 7500.0f, 1.0f, "Hz" },
        { "warmth", "Warmth", ParamType::Float, 0.0f, 1.0f, 0.25f, 0.01f, "" },
        { "modRate", "Mod Rate", ParamType::Float, 0.0f, 5.0f, 0.0f, 0.01f, "Hz" },
        { "modDepth", "Mod Depth", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "duck", "Duck", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "width", "Width", ParamType::Float, 0.0f, 2.0f, 1.0f, 0.01f, "" },
        { "drive", "Drive", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashDelay::prepareImpl()
{
    const int maxDelay = static_cast<int> (sampleRate * 2.2) + 8;
    delayL.prepare (maxDelay);
    delayR.prepare (maxDelay);
    delaySmooth.prepare (sampleRate, 30.0f, 0.25f * static_cast<float> (sampleRate));
    duckEnv.prepare (sampleRate, 8.0f, 120.0f);
    dirty = true;
    updateFilters();
}

void CashDelay::resetImpl()
{
    delayL.reset();
    delayR.reset();
    duckEnv.reset();
    modPhase = 0.0f;
    delaySmooth.snap (resolvedDelayMs() * 0.001f * static_cast<float> (sampleRate));
    for (int ch = 0; ch < 2; ++ch)
    {
        hp[ch].reset();
        lp[ch].reset();
    }
}

void CashDelay::onParameterChanged (int, float) { dirty = true; }

void CashDelay::updateFilters()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        hp[ch].setHighpass (sampleRate, param ("hpf"), 0.707f);
        lp[ch].setLowpass (sampleRate, param ("lpf"), 0.707f);
    }
    dirty = false;
}

float CashDelay::resolvedDelayMs() const noexcept
{
    const int note = static_cast<int> (param ("note") + 0.5f);
    const float beatMs = 60000.0f / static_cast<float> (tempoBpm);
    switch (note)
    {
        case 0: return beatMs * 2.0f;
        case 1: return beatMs;
        case 2: return beatMs * 0.5f;
        case 3: return beatMs * 0.25f;
        case 4: return 80.0f;
        default: return param ("timeMs");
    }
}

void CashDelay::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateFilters();

    delaySmooth.setTarget (resolvedDelayMs() * 0.001f * static_cast<float> (sampleRate));
    const float feedback = param ("feedback");
    const float mix = param ("mix");
    const bool ping = param ("pingpong") >= 0.5f;
    const float warmth = param ("warmth");
    const float modRate = param ("modRate");
    const float modDepth = param ("modDepth");
    const float duck = param ("duck");
    const float width = param ("width");
    const float drive = param ("drive");
    const float outGain = dsp::dbToGain (param ("output"));

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float mod = std::sin (2.0f * dsp::kPi * modPhase) * modDepth * 0.012f * static_cast<float> (sampleRate);
        modPhase += modRate / static_cast<float> (sampleRate);
        if (modPhase >= 1.0f)
            modPhase -= 1.0f;
        const float d = std::max (1.0f, delaySmooth.next() + mod);
        const float inL = buffer.getSample (0, i);
        const float inR = buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : inL;
        float tapL = delayL.read (d);
        float tapR = delayR.read (d);
        tapL = lp[0].process (hp[0].process (tapL));
        tapR = lp[1].process (hp[1].process (tapR));
        tapL = std::tanh (tapL * (1.0f + warmth * 1.5f + drive * 3.0f));
        tapR = std::tanh (tapR * (1.0f + warmth * 1.5f + drive * 3.0f));
        const float duckGain = 1.0f - duck * dsp::clamp (duckEnv.process (std::max (std::abs (inL), std::abs (inR))) * 2.2f, 0.0f, 1.0f);
        tapL *= duckGain;
        tapR *= duckGain;
        const float mid = 0.5f * (tapL + tapR);
        const float side = 0.5f * (tapL - tapR) * width;
        tapL = mid + side;
        tapR = mid - side;

        if (ping)
        {
            delayL.push (inL + tapR * feedback);
            delayR.push (inR + tapL * feedback);
        }
        else
        {
            delayL.push (inL + tapL * feedback);
            delayR.push (inR + tapR * feedback);
        }

        buffer.setSample (0, i, (inL * (1.0f - mix) + tapL * mix) * outGain);
        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, i, (inR * (1.0f - mix) + tapR * mix) * outGain);
    }
    setGainReductionDb (0.0f);
}

} // namespace cash
