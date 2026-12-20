#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashLevel::parameterLayout() const
{
    return {
        { "amount", "Level", ParamType::Float, 0.0f, 1.0f, 0.45f, 0.01f, "" },
        { "gate", "Gate", ParamType::Float, -80.0f, -20.0f, -55.0f, 0.1f, "dB" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "attack", "Attack", ParamType::Float, 1.0f, 80.0f, 12.0f, 0.1f, "ms" },
        { "release", "Release", ParamType::Float, 20.0f, 600.0f, 140.0f, 1.0f, "ms" },
        { "ratio", "Ratio", ParamType::Float, 0.5f, 2.0f, 1.0f, 0.01f, "" },
        { "makeup", "Makeup", ParamType::Float, -6.0f, 12.0f, 0.0f, 0.1f, "dB" },
        { "gateRange", "Gate Range", ParamType::Float, 6.0f, 60.0f, 26.0f, 0.1f, "dB" },
        { "scHpf", "SC HPF", ParamType::Float, 20.0f, 300.0f, 20.0f, 1.0f, "Hz" },
    };
}

void CashLevel::prepareImpl()
{
    env.prepare (sampleRate, param ("attack"), param ("release"));
    gateEnv.prepare (sampleRate, 2.0f, 80.0f);
    gainSmooth.prepare (sampleRate, 15.0f, 1.0f);
    dirty = true;
}

void CashLevel::onParameterChanged (int, float)
{
    dirty = true;
    env.setTimes (sampleRate, param ("attack"), param ("release"));
}

void CashLevel::resetImpl()
{
    env.reset();
    gateEnv.reset();
    gainSmooth.snap (1.0f);
    lastGr = 0.0f;
    scHp[0].reset();
    scHp[1].reset();
}

void CashLevel::processImpl (juce::AudioBuffer<float>& buffer)
{
    const float amount = param ("amount");
    const float thresholdDb = -8.0f - amount * 28.0f;
    const float ratio = (1.5f + amount * 6.5f) * param ("ratio");
    const float gateThr = dsp::dbToGain (param ("gate"));
    const float outGain = dsp::dbToGain (param ("output"));
    const float gateFloor = dsp::dbToGain (-param ("gateRange"));
    const bool useSc = param ("scHpf") > 21.0f;
    if (dirty)
    {
        scHp[0].setHighpass (sampleRate, param ("scHpf"), 0.707f);
        scHp[1].setHighpass (sampleRate, param ("scHpf"), 0.707f);
        dirty = false;
    }
    float maxGr = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float det = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float x = buffer.getSample (ch, i);
            if (useSc)
                x = scHp[std::min (ch, 1)].process (x);
            det = std::max (det, std::abs (x));
        }

        const float e = env.process (det);
        const float envDb = dsp::gainToDb (e);
        float grDb = 0.0f;
        if (envDb > thresholdDb)
            grDb = (envDb - thresholdDb) * (1.0f - 1.0f / ratio);

        const float autoMakeup = amount * 10.0f + param ("makeup");
        float g = dsp::dbToGain (-grDb + autoMakeup);

        const float ge = gateEnv.process (det);
        if (ge < gateThr)
            g *= dsp::clamp (ge / std::max (gateThr, 1.0e-6f), gateFloor, 1.0f);

        gainSmooth.setTarget (g);
        const float sg = gainSmooth.next() * outGain;
        maxGr = std::max (maxGr, grDb);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, buffer.getSample (ch, i) * sg);
    }

    lastGr = maxGr;
    setGainReductionDb (lastGr);
}

} // namespace cash
