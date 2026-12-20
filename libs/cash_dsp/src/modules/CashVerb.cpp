#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashVerb::parameterLayout() const
{
    static const char* modes[] = { "Hall", "Plate", "Room", "Chamber", "Spring" };
    return {
        { "mode", "Mode", ParamType::Choice, 0.0f, 4.0f, 0.0f, 1.0f, "", modes, 5 },
        { "decay", "Decay", ParamType::Float, 0.2f, 8.0f, 2.4f, 0.01f, "s" },
        { "predelay", "Pre-Delay", ParamType::Float, 0.0f, 120.0f, 18.0f, 0.1f, "ms" },
        { "damping", "Damping", ParamType::Float, 0.0f, 1.0f, 0.45f, 0.01f, "" },
        { "hpf", "HPF", ParamType::Float, 40.0f, 600.0f, 180.0f, 1.0f, "Hz" },
        { "lpf", "LPF", ParamType::Float, 2000.0f, 16000.0f, 9000.0f, 1.0f, "Hz" },
        { "width", "Width", ParamType::Float, 0.0f, 1.0f, 0.8f, 0.01f, "" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 0.18f, 0.01f, "" },
        { "size", "Size", ParamType::Float, 0.4f, 1.6f, 1.0f, 0.01f, "" },
        { "diffusion", "Diffusion", ParamType::Float, 0.0f, 1.0f, 1.0f, 0.01f, "" },
        { "modRate", "Mod Rate", ParamType::Float, 0.0f, 2.0f, 0.0f, 0.01f, "Hz" },
        { "modDepth", "Mod Depth", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashVerb::prepareImpl()
{
    predelay.prepare (static_cast<int> (sampleRate * 0.15) + 8);
    dirty = true;
    updateNetwork();
}

void CashVerb::resetImpl()
{
    predelay.reset();
    for (int i = 0; i < kLines; ++i)
    {
        lines[i].reset();
        damp[i].reset();
    }
    for (int ch = 0; ch < 2; ++ch)
    {
        hp[ch].reset();
        lp[ch].reset();
    }
    modPhase = 0.0f;
}

void CashVerb::onParameterChanged (int, float) { dirty = true; }

void CashVerb::updateNetwork()
{
    const int mode = static_cast<int> (param ("mode") + 0.5f);
    const float size = param ("size");
    const float modeScale[] = { 1.0f, 0.72f, 0.55f, 0.84f, 0.48f };
    const float baseMs[kLines] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.0f, 61.3f, 71.9f, 79.3f };
    const float decay = param ("decay");
    float avgDelay = 0.0f;
    for (int i = 0; i < kLines; ++i)
    {
        const float ms = baseMs[i] * modeScale[juce::jlimit (0, 4, mode)] * size;
        lineLength[i] = std::max (8, static_cast<int> (ms * 0.001f * static_cast<float> (sampleRate)));
        lines[i].prepare (lineLength[i] + 64);
        avgDelay += static_cast<float> (lineLength[i]);
        const float dampHz = 12000.0f - param ("damping") * (mode == 1 || mode == 4 ? 5000.0f : 8000.0f);
        damp[i].setLowpass (sampleRate, dampHz, 0.707f);
    }
    avgDelay /= static_cast<float> (kLines);
    feedback = std::pow (10.0f, (-3.0f * avgDelay) / (decay * static_cast<float> (sampleRate)));
    feedback = dsp::clamp (feedback, 0.0f, 0.98f);

    for (int ch = 0; ch < 2; ++ch)
    {
        hp[ch].setHighpass (sampleRate, param ("hpf"), 0.707f);
        lp[ch].setLowpass (sampleRate, param ("lpf"), 0.707f);
    }
    dirty = false;
}

void CashVerb::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateNetwork();

    const float preSamples = param ("predelay") * 0.001f * static_cast<float> (sampleRate);
    const float width = param ("width");
    const float mix = param ("mix");
    const float diffusion = param ("diffusion");
    const float modRate = param ("modRate");
    const float modDepth = param ("modDepth");
    const float outGain = dsp::dbToGain (param ("output"));

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float inL = buffer.getSample (0, i);
        const float inR = buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : inL;
        const float mono = 0.5f * (inL + inR);
        predelay.push (mono);
        const float pre = predelay.read (std::max (1.0f, preSamples));

        const float mod = std::sin (2.0f * dsp::kPi * modPhase) * modDepth * 18.0f;
        modPhase += modRate / static_cast<float> (sampleRate);
        if (modPhase >= 1.0f)
            modPhase -= 1.0f;

        float reads[kLines];
        float sum = 0.0f;
        for (int n = 0; n < kLines; ++n)
        {
            if (modDepth < 0.0001f)
                reads[n] = damp[n].process (lines[n].readInt (lineLength[n]));
            else
            {
                const float tap = static_cast<float> (lineLength[n]) + ((n & 1) ? mod : -mod);
                reads[n] = damp[n].process (lines[n].read (std::max (1.0f, tap)));
            }
            sum += reads[n];
        }
        const float house = sum * (2.0f / static_cast<float> (kLines)) * (0.35f + diffusion * 0.65f);
        for (int n = 0; n < kLines; ++n)
            lines[n].push (pre + (reads[n] - house) * feedback);

        float wetL = reads[0] + reads[2] + reads[4] + reads[6];
        float wetR = reads[1] + reads[3] + reads[5] + reads[7];
        wetL = lp[0].process (hp[0].process (wetL * 0.35f));
        wetR = lp[1].process (hp[1].process (wetR * 0.35f));
        const float mid = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * (0.2f + width * 1.4f);
        wetL = mid + side;
        wetR = mid - side;

        buffer.setSample (0, i, (inL * (1.0f - mix) + wetL * mix) * outGain);
        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, i, (inR * (1.0f - mix) + wetR * mix) * outGain);
    }
    setGainReductionDb (0.0f);
}

} // namespace cash
