#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashEQ::parameterLayout() const
{
    static const char* modes[] = { "Channel", "Telephone" };
    static const char* slopes[] = { "12 dB", "24 dB" };
    static const char* types[] = { "Bell", "Low Shelf", "High Shelf" };

    std::vector<ParamDesc> layout = {
        { "mode", "Mode", ParamType::Choice, 0.0f, 1.0f, 0.0f, 1.0f, "", modes, 2 },
        { "hpfFreq", "HPF", ParamType::Float, 20.0f, 400.0f, 30.0f, 1.0f, "Hz" },
        { "hpfSlope", "HPF Slope", ParamType::Choice, 0.0f, 1.0f, 0.0f, 1.0f, "", slopes, 2 },
        { "lpfFreq", "LPF", ParamType::Float, 1000.0f, 20000.0f, 20000.0f, 1.0f, "Hz" },
        { "airFreq", "Air Freq", ParamType::Float, 8000.0f, 20000.0f, 12000.0f, 1.0f, "Hz" },
        { "airGain", "Air", ParamType::Float, -12.0f, 12.0f, 0.0f, 0.1f, "dB" },
        { "telHpf", "Tel HPF", ParamType::Float, 150.0f, 600.0f, 300.0f, 1.0f, "Hz" },
        { "telLpf", "Tel LPF", ParamType::Float, 2500.0f, 6000.0f, 4200.0f, 1.0f, "Hz" },
        { "airQ", "Air Q", ParamType::Float, 0.3f, 2.0f, 0.7f, 0.01f, "" },
        { "drive", "Drive", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "analog", "Analog", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
    };

    static const char* freqIds[kBands] = { "b1Freq", "b2Freq", "b3Freq", "b4Freq", "b5Freq", "b6Freq", "b7Freq" };
    static const char* gainIds[kBands] = { "b1Gain", "b2Gain", "b3Gain", "b4Gain", "b5Gain", "b6Gain", "b7Gain" };
    static const char* qIds[kBands] = { "b1Q", "b2Q", "b3Q", "b4Q", "b5Q", "b6Q", "b7Q" };
    static const char* typeIds[kBands] = { "b1Type", "b2Type", "b3Type", "b4Type", "b5Type", "b6Type", "b7Type" };
    const float defaultFreq[kBands] = { 80.0f, 150.0f, 550.0f, 1200.0f, 3500.0f, 8000.0f, 12000.0f };
    for (int i = 0; i < kBands; ++i)
    {
        layout.push_back ({ freqIds[i], "Band Freq", ParamType::Float, 30.0f, 18000.0f, defaultFreq[i], 1.0f, "Hz" });
        layout.push_back ({ gainIds[i], "Band Gain", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" });
        layout.push_back ({ qIds[i], "Band Q", ParamType::Float, 0.2f, 8.0f, 0.9f, 0.01f, "" });
        layout.push_back ({ typeIds[i], "Band Type", ParamType::Choice, 0.0f, 2.0f, i == 0 ? 1.0f : (i >= 5 ? 2.0f : 0.0f), 1.0f, "", types, 3 });
    }
    return layout;
}

void CashEQ::prepareImpl()
{
    dirty = true;
    updateFilters();
}

void CashEQ::resetImpl()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        hpf1[ch].reset();
        hpf2[ch].reset();
        lpf1[ch].reset();
        lpf2[ch].reset();
        air[ch].reset();
        for (int b = 0; b < kBands; ++b)
            bands[b][ch].reset();
    }
}

void CashEQ::onParameterChanged (int, float)
{
    dirty = true;
}

void CashEQ::updateFilters()
{
    const bool telephone = param ("mode") >= 0.5f;
    const float hpf = telephone ? param ("telHpf") : param ("hpfFreq");
    const float lpf = telephone ? param ("telLpf") : param ("lpfFreq");
    const bool steep = telephone || param ("hpfSlope") >= 0.5f;

    for (int ch = 0; ch < 2; ++ch)
    {
        hpf1[ch].setHighpass (sampleRate, hpf, 0.707f);
        hpf2[ch].setHighpass (sampleRate, hpf, 0.707f);
        if (! steep)
            hpf2[ch].setIdentity();

        lpf1[ch].setLowpass (sampleRate, lpf, 0.707f);
        lpf2[ch].setLowpass (sampleRate, lpf, 0.707f);
        if (! telephone && lpf >= 19000.0f)
        {
            lpf1[ch].setIdentity();
            lpf2[ch].setIdentity();
        }
        else if (! telephone)
        {
            lpf2[ch].setIdentity();
        }

        air[ch].setHighShelf (sampleRate, param ("airFreq"), param ("airQ"), telephone ? 0.0f : param ("airGain"));

        for (int b = 0; b < kBands; ++b)
        {
            static const char* freqIds[kBands] = { "b1Freq", "b2Freq", "b3Freq", "b4Freq", "b5Freq", "b6Freq", "b7Freq" };
            static const char* gainIds[kBands] = { "b1Gain", "b2Gain", "b3Gain", "b4Gain", "b5Gain", "b6Gain", "b7Gain" };
            static const char* qIds[kBands] = { "b1Q", "b2Q", "b3Q", "b4Q", "b5Q", "b6Q", "b7Q" };
            static const char* typeIds[kBands] = { "b1Type", "b2Type", "b3Type", "b4Type", "b5Type", "b6Type", "b7Type" };
            const float freq = param (freqIds[b]);
            const float gain = telephone ? 0.0f : param (gainIds[b]);
            const float q = param (qIds[b]);
            const int type = static_cast<int> (param (typeIds[b]) + 0.5f);
            if (type == 1)
                bands[b][ch].setLowShelf (sampleRate, freq, q, gain);
            else if (type == 2)
                bands[b][ch].setHighShelf (sampleRate, freq, q, gain);
            else
                bands[b][ch].setPeak (sampleRate, freq, q, gain);
        }
    }
    dirty = false;
}

float CashEQ::magnitudeDb (float freqHz) const
{
    auto mag = [&] (const dsp::Biquad& f) -> float
    {
        const float w = 2.0f * dsp::kPi * freqHz / static_cast<float> (sampleRate);
        const float c1 = std::cos (w), s1 = std::sin (w);
        const float c2 = std::cos (2.0f * w), s2 = std::sin (2.0f * w);
        const float nr = f.b0 + f.b1 * c1 + f.b2 * c2;
        const float ni = -(f.b1 * s1 + f.b2 * s2);
        const float dr = 1.0f + f.a1 * c1 + f.a2 * c2;
        const float di = -(f.a1 * s1 + f.a2 * s2);
        const float num = std::sqrt (nr * nr + ni * ni);
        const float den = std::sqrt (dr * dr + di * di);
        return num / std::max (den, 1.0e-9f);
    };

    float g = mag (hpf1[0]);
    if (param ("mode") >= 0.5f || param ("hpfSlope") >= 0.5f)
        g *= mag (hpf2[0]);
    for (int b = 0; b < kBands; ++b)
        g *= mag (bands[b][0]);
    g *= mag (air[0]);
    g *= mag (lpf1[0]);
    if (param ("mode") >= 0.5f)
        g *= mag (lpf2[0]);
    return dsp::gainToDb (g);
}

void CashEQ::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
        updateFilters();

    const bool steep = param ("mode") >= 0.5f || param ("hpfSlope") >= 0.5f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const int c = std::min (ch, 1);
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float x = hpf1[c].process (data[i]);
            if (steep)
                x = hpf2[c].process (x);
            for (int b = 0; b < kBands; ++b)
                x = bands[b][c].process (x);
            x = air[c].process (x);
            x = lpf1[c].process (x);
            if (param ("mode") >= 0.5f)
                x = lpf2[c].process (x);
            const float drive = param ("drive");
            const float analog = param ("analog");
            if (drive > 0.001f || analog > 0.001f)
            {
                const float driven = x * (1.0f + drive * 3.0f);
                x = driven / (1.0f + std::abs (driven) * (0.15f + analog * 0.55f));
            }
            data[i] = x * dsp::dbToGain (param ("output"));
        }
    }
    setGainReductionDb (0.0f);
}

} // namespace cash
