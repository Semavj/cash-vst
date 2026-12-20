#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashBus::parameterLayout() const
{
    return {
        { "threshold", "Threshold", ParamType::Float, -40.0f, 0.0f, -16.0f, 0.1f, "dB" },
        { "blend", "FET/Opto", ParamType::Float, 0.0f, 1.0f, 0.65f, 0.01f, "" },
        { "scHpf", "SC HPF", ParamType::Float, 20.0f, 300.0f, 90.0f, 1.0f, "Hz" },
        { "mix", "Parallel", ParamType::Float, 0.0f, 1.0f, 0.35f, 0.01f, "" },
        { "makeup", "Makeup", ParamType::Float, 0.0f, 18.0f, 4.0f, 0.1f, "dB" },
        { "fetAttack", "FET Attack", ParamType::Float, 0.05f, 10.0f, 0.4f, 0.01f, "ms" },
        { "fetRelease", "FET Release", ParamType::Float, 20.0f, 400.0f, 80.0f, 1.0f, "ms" },
        { "optoAttack", "Opto Attack", ParamType::Float, 1.0f, 80.0f, 12.0f, 0.1f, "ms" },
        { "optoRelease", "Opto Release", ParamType::Float, 40.0f, 800.0f, 280.0f, 1.0f, "ms" },
        { "fetRatio", "FET Ratio", ParamType::Float, 2.0f, 20.0f, 8.0f, 0.1f, ":1" },
        { "optoRatio", "Opto Ratio", ParamType::Float, 1.5f, 8.0f, 3.0f, 0.1f, ":1" },
        { "drive", "Drive", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashBus::prepareImpl()
{
    fetEnv.prepare (sampleRate, param ("fetAttack"), param ("fetRelease"));
    optoEnv.prepare (sampleRate, param ("optoAttack"), param ("optoRelease"));
    dirty = true;
}

void CashBus::resetImpl()
{
    fetEnv.reset();
    optoEnv.reset();
    lastGr = 0.0f;
    scHp[0].reset();
    scHp[1].reset();
}

void CashBus::onParameterChanged (int, float)
{
    dirty = true;
    fetEnv.setTimes (sampleRate, param ("fetAttack"), param ("fetRelease"));
    optoEnv.setTimes (sampleRate, param ("optoAttack"), param ("optoRelease"));
}

void CashBus::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
    {
        scHp[0].setHighpass (sampleRate, param ("scHpf"), 0.707f);
        scHp[1].setHighpass (sampleRate, param ("scHpf"), 0.707f);
        dirty = false;
    }

    const float threshold = dsp::dbToGain (param ("threshold"));
    const float blend = param ("blend");
    const float mix = param ("mix");
    const float makeup = dsp::dbToGain (param ("makeup"));
    const float fetRatio = param ("fetRatio");
    const float optoRatio = param ("optoRatio");
    const float drive = 1.15f + param ("drive") * 1.4f;
    const float outGain = dsp::dbToGain (param ("output"));
    float maxGr = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float det = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            det = std::max (det, std::abs (scHp[std::min (ch, 1)].process (buffer.getSample (ch, i))));

        const float fet = fetEnv.process (det);
        const float opto = optoEnv.process (det);
        auto grFrom = [&] (float env, float ratio)
        {
            if (env <= threshold)
                return 1.0f;
            const float over = env / threshold;
            return std::pow (over, 1.0f / std::max (ratio, 1.0f) - 1.0f);
        };
        const float gFet = grFrom (fet, fetRatio);
        const float gOpto = grFrom (opto, optoRatio);
        const float g = (gFet * blend + gOpto * (1.0f - blend)) * makeup;
        maxGr = std::max (maxGr, -dsp::gainToDb (std::max (g / makeup, 1.0e-6f)));

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float x = buffer.getSample (ch, i);
            const float smashed = std::tanh (x * g * drive);
            buffer.setSample (ch, i, (x * (1.0f - mix) + smashed * mix) * outGain);
        }
    }

    lastGr = maxGr;
    setGainReductionDb (lastGr);
}

} // namespace cash
