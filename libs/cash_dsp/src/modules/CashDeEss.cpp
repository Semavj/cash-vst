#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashDeEss::parameterLayout() const
{
    static const char* modes[] = { "Split", "Wide" };
    return {
        { "freq", "Frequency", ParamType::Float, 3000.0f, 10000.0f, 4800.0f, 1.0f, "Hz" },
        { "threshold", "Threshold", ParamType::Float, -60.0f, 0.0f, -28.0f, 0.1f, "dB" },
        { "range", "Range", ParamType::Float, 0.0f, 18.0f, 6.0f, 0.1f, "dB" },
        { "mode", "Mode", ParamType::Choice, 0.0f, 1.0f, 0.0f, 1.0f, "", modes, 2 },
        { "listen", "Listen", ParamType::Bool, 0.0f, 1.0f, 0.0f, 1.0f, "" },
        { "attack", "Attack", ParamType::Float, 0.1f, 20.0f, 0.4f, 0.1f, "ms" },
        { "release", "Release", ParamType::Float, 10.0f, 200.0f, 40.0f, 1.0f, "ms" },
        { "q", "Bandwidth", ParamType::Float, 0.4f, 4.0f, 1.4f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -12.0f, 12.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashDeEss::prepareImpl()
{
    env.prepare (sampleRate, param ("attack"), param ("release"));
    dirty = true;
    updateFilters();
}

void CashDeEss::resetImpl()
{
    env.reset();
    lastGr = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        detect[ch].reset();
        splitHp[ch].reset();
        splitLp[ch].reset();
    }
}

void CashDeEss::onParameterChanged (int, float)
{
    dirty = true;
    env.setTimes (sampleRate, param ("attack"), param ("release"));
}

void CashDeEss::updateFilters()
{
    const float freq = param ("freq");
    for (int ch = 0; ch < 2; ++ch)
    {
        detect[ch].setBandpass (sampleRate, freq, param ("q"));
        splitHp[ch].setHighpass (sampleRate, freq * 0.85f, 0.707f);
        splitLp[ch].setLowpass (sampleRate, freq * 0.85f, 0.707f);
    }
    dirty = false;
}

void CashDeEss::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateFilters();

    const float threshold = dsp::dbToGain (param ("threshold"));
    const float rangeDb = param ("range");
    const bool wide = param ("mode") >= 0.5f;
    const bool listen = param ("listen") >= 0.5f;
    float maxGr = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float sib = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            sib = std::max (sib, std::abs (detect[std::min (ch, 1)].process (buffer.getSample (ch, i))));

        const float e = env.process (sib);
        float grDb = 0.0f;
        if (e > threshold)
        {
            const float over = dsp::gainToDb (e / threshold);
            grDb = dsp::clamp (over * 0.85f, 0.0f, rangeDb);
        }
        maxGr = std::max (maxGr, grDb);
        const float highGain = dsp::dbToGain (-grDb);
        const float wideGain = dsp::dbToGain (-grDb * 0.65f);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const int c = std::min (ch, 1);
            const float x = buffer.getSample (ch, i);
            const float low = splitLp[c].process (x);
            const float high = x - low; // complementary split so the idle crossover stays flat
            float y = wide ? x * wideGain : (low + high * highGain);
            if (listen)
                y = high;
            buffer.setSample (ch, i, y * dsp::dbToGain (param ("output")));
        }
    }

    lastGr = maxGr;
    setGainReductionDb (lastGr);
    setTelemetryExtra (0, env.env);
    setTelemetryExtra (1, param ("freq"));
    setTelemetryExtra (2, maxGr);
}

} // namespace cash
