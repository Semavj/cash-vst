#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashGate::parameterLayout() const
{
    static const char* modes[] = { "Broadband", "Tonal" };
    return {
        { "threshold", "Threshold", ParamType::Float, -80.0f, 0.0f, -48.0f, 0.1f, "dB" },
        { "reduction", "Reduction", ParamType::Float, 0.0f, 60.0f, 24.0f, 0.1f, "dB" },
        { "attack", "Attack", ParamType::Float, 0.1f, 50.0f, 2.0f, 0.1f, "ms" },
        { "release", "Release", ParamType::Float, 10.0f, 500.0f, 80.0f, 1.0f, "ms" },
        { "mode", "Mode", ParamType::Choice, 0.0f, 1.0f, 0.0f, 1.0f, "", modes, 2 },
        { "hold", "Hold", ParamType::Float, 0.0f, 400.0f, 0.0f, 1.0f, "ms" },
        { "hysteresis", "Hysteresis", ParamType::Float, 0.0f, 12.0f, 0.0f, 0.1f, "dB" },
        { "range", "Range", ParamType::Float, 0.0f, 80.0f, 80.0f, 0.1f, "dB" },
        { "scHpf", "SC HPF", ParamType::Float, 20.0f, 400.0f, 20.0f, 1.0f, "Hz" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashGate::prepareImpl()
{
    env.prepare (sampleRate, param ("attack"), param ("release"));
    gainSmooth.prepare (sampleRate, 8.0f, 1.0f);
    toneL.setHighpass (sampleRate, 120.0f, 0.707f);
    toneR.setHighpass (sampleRate, 120.0f, 0.707f);
    scHpL.setHighpass (sampleRate, param ("scHpf"), 0.707f);
    scHpR.setHighpass (sampleRate, param ("scHpf"), 0.707f);
}

void CashGate::resetImpl()
{
    env.reset();
    gainSmooth.snap (1.0f);
    toneL.reset();
    toneR.reset();
    scHpL.reset();
    scHpR.reset();
    currentGain = 1.0f;
    holdLeft = 0;
    gateOpen = true;
}

void CashGate::onParameterChanged (int, float)
{
    env.setTimes (sampleRate, param ("attack"), param ("release"));
    scHpL.setHighpass (sampleRate, param ("scHpf"), 0.707f);
    scHpR.setHighpass (sampleRate, param ("scHpf"), 0.707f);
}

void CashGate::processImpl (juce::AudioBuffer<float>& buffer)
{
    const float threshold = dsp::dbToGain (param ("threshold"));
    const float closeThr = dsp::dbToGain (param ("threshold") - param ("hysteresis"));
    const float floorGain = std::max (dsp::dbToGain (-param ("reduction")), dsp::dbToGain (-param ("range")));
    const bool tonal = param ("mode") >= 0.5f;
    const int holdSamples = static_cast<int> (param ("hold") * 0.001f * static_cast<float> (sampleRate));
    const float outGain = dsp::dbToGain (param ("output"));
    const bool useSc = param ("scHpf") > 21.0f;
    float minGain = 1.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float detect = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float x = buffer.getSample (ch, i);
            if (tonal)
                x = (ch == 0 ? toneL : toneR).process (x);
            if (useSc)
                x = (ch == 0 ? scHpL : scHpR).process (x);
            detect = std::max (detect, std::abs (x));
        }

        const float e = env.process (detect);
        if (e >= threshold)
        {
            gateOpen = true;
            holdLeft = holdSamples;
        }
        else if (holdLeft > 0)
        {
            --holdLeft;
        }
        else if (e < closeThr)
        {
            gateOpen = false;
        }

        float target = 1.0f;
        if (! gateOpen)
        {
            const float ratio = e / std::max (threshold, 1.0e-6f);
            target = floorGain + (1.0f - floorGain) * ratio * ratio;
        }

        gainSmooth.setTarget (target);
        const float g = gainSmooth.next();
        minGain = std::min (minGain, g);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, buffer.getSample (ch, i) * g * outGain);
    }

    currentGain = minGain;
    setGainReductionDb (-dsp::gainToDb (std::max (minGain, 1.0e-6f)));
}

} // namespace cash
