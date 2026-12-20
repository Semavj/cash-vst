#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashMaster::parameterLayout() const
{
    return {
        { "weight", "Weight", ParamType::Float, -6.0f, 6.0f, 1.2f, 0.1f, "dB" },
        { "mid", "Mid Sculpt", ParamType::Float, -6.0f, 6.0f, 0.8f, 0.1f, "dB" },
        { "glue", "Glue", ParamType::Float, 0.0f, 1.0f, 0.35f, 0.01f, "" },
        { "sheen", "Sheen", ParamType::Float, 0.0f, 1.0f, 0.2f, 0.01f, "" },
        { "width", "Width", ParamType::Float, 0.0f, 2.0f, 1.0f, 0.01f, "" },
        { "ceiling", "Ceiling", ParamType::Float, -2.0f, 0.0f, -0.1f, 0.01f, "dBTP" },
        { "input", "Input", ParamType::Float, -12.0f, 12.0f, 0.0f, 0.1f, "dB" },
        { "weightFreq", "Weight Freq", ParamType::Float, 40.0f, 180.0f, 90.0f, 1.0f, "Hz" },
        { "midFreq", "Mid Freq", ParamType::Float, 400.0f, 3000.0f, 1200.0f, 1.0f, "Hz" },
        { "sheenFreq", "Sheen Freq", ParamType::Float, 4000.0f, 14000.0f, 8000.0f, 1.0f, "Hz" },
        { "glueAttack", "Glue Attack", ParamType::Float, 1.0f, 80.0f, 15.0f, 0.1f, "ms" },
        { "glueRelease", "Glue Release", ParamType::Float, 40.0f, 600.0f, 180.0f, 1.0f, "ms" },
        { "bassMono", "Bass Mono", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -12.0f, 12.0f, 0.0f, 0.1f, "dB" },
    };
}

int CashMaster::latencySamples() const
{
    return limiter.latencySamples();
}

void CashMaster::prepareImpl()
{
    glueEnv.prepare (sampleRate, param ("glueAttack"), param ("glueRelease"));
    for (auto& e : bandEnv)
        e.prepare (sampleRate, 10.0f, 140.0f);
    limiter.prepare (sampleRate, maxBlockSize, numChannels);
    dirty = true;
    updateFilters();
}

void CashMaster::resetImpl()
{
    glueEnv.reset();
    for (auto& e : bandEnv)
        e.reset();
    limiter.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelf[ch].reset();
        midPeak[ch].reset();
        highShelf[ch].reset();
        lowLp[ch].reset();
        highHp[ch].reset();
    }
}

void CashMaster::onParameterChanged (int, float)
{
    dirty = true;
    glueEnv.setTimes (sampleRate, param ("glueAttack"), param ("glueRelease"));
    limiter.setParameter ("ceiling", param ("ceiling"));
}

void CashMaster::updateFilters()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelf[ch].setLowShelf (sampleRate, param ("weightFreq"), 0.7f, param ("weight"));
        midPeak[ch].setPeak (sampleRate, param ("midFreq"), 0.8f, param ("mid"));
        highShelf[ch].setHighShelf (sampleRate, param ("sheenFreq"), 0.7f, param ("sheen") * 3.0f);
        lowLp[ch].setLowpass (sampleRate, 180.0f, 0.707f);
        highHp[ch].setHighpass (sampleRate, 3500.0f, 0.707f);
    }
    limiter.setParameter ("ceiling", param ("ceiling"));
    dirty = false;
}

void CashMaster::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateFilters();

    const float glue = param ("glue");
    const float sheen = param ("sheen");
    const float width = param ("width");
    const float inGain = dsp::dbToGain (param ("input"));
    const float outGain = dsp::dbToGain (param ("output"));
    const float bassMono = param ("bassMono");
    float maxGr = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float det = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const int c = std::min (ch, 1);
            float x = buffer.getSample (ch, i) * inGain;
            x = highShelf[c].process (midPeak[c].process (lowShelf[c].process (x)));
            buffer.setSample (ch, i, x);
            det = std::max (det, std::abs (x));
        }

        const float e = glueEnv.process (det);
        float g = 1.0f;
        const float thr = dsp::dbToGain (-14.0f - glue * 8.0f);
        if (e > thr)
            g = std::pow (e / thr, -glue * 0.45f);
        maxGr = std::max (maxGr, -dsp::gainToDb (g));

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float x = buffer.getSample (ch, i) * g;
            x += std::tanh (x * (1.0f + sheen * 1.8f)) * sheen * 0.15f;
            buffer.setSample (ch, i, x);
        }

        if (buffer.getNumChannels() > 1)
        {
            float mid = 0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i));
            float side = 0.5f * (buffer.getSample (0, i) - buffer.getSample (1, i)) * width;
            if (bassMono > 0.001f)
            {
                const float low = lowLp[0].process (side);
                side -= low * bassMono;
            }
            buffer.setSample (0, i, (mid + side) * outGain);
            buffer.setSample (1, i, (mid - side) * outGain);
        }
        else
        {
            buffer.setSample (0, i, buffer.getSample (0, i) * outGain);
        }
    }

    limiter.process (buffer);
    setGainReductionDb (std::max (maxGr, limiter.meters().gainReductionDb));
    const float rms = buffer.getRMSLevel (0, 0, buffer.getNumSamples());
    setTelemetryExtra (0, maxGr);
    setTelemetryExtra (1, limiter.meters().gainReductionDb);
    setTelemetryExtra (2, dsp::gainToDb (rms) - 0.691f);
}

} // namespace cash
