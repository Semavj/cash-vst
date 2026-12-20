#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashLimit::parameterLayout() const
{
    static const char* styles[] = { "Clean", "Punch", "Clip" };
    return {
        { "ceiling", "Ceiling", ParamType::Float, -6.0f, 0.0f, -0.1f, 0.01f, "dBTP" },
        { "release", "Release", ParamType::Float, 10.0f, 400.0f, 80.0f, 1.0f, "ms" },
        { "lookahead", "Lookahead", ParamType::Float, 0.5f, 5.0f, 1.5f, 0.1f, "ms" },
        { "truePeak", "True Peak", ParamType::Bool, 0.0f, 1.0f, 1.0f, 1.0f, "" },
        { "input", "Input", ParamType::Float, -12.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "link", "Stereo Link", ParamType::Float, 0.0f, 1.0f, 1.0f, 0.01f, "" },
        { "attack", "Attack", ParamType::Float, 0.05f, 8.0f, 0.05f, 0.01f, "ms" },
        { "style", "Style", ParamType::Choice, 0.0f, 2.0f, 0.0f, 1.0f, "", styles, 3 },
        { "output", "Output", ParamType::Float, -12.0f, 6.0f, 0.0f, 0.1f, "dB" },
    };
}

int CashLimit::latencySamples() const
{
    return lookahead;
}

void CashLimit::prepareImpl()
{
    lookahead = std::max (8, static_cast<int> (param ("lookahead") * 0.001f * static_cast<float> (sampleRate)));
    delayL.prepare (lookahead + 8);
    delayR.prepare (lookahead + 8);
    peakWindow.assign (static_cast<size_t> (lookahead), 0.0f);
    windowWrite = 0;
    gain = 1.0f;
}

void CashLimit::resetImpl()
{
    delayL.reset();
    delayR.reset();
    std::fill (peakWindow.begin(), peakWindow.end(), 0.0f);
    windowWrite = 0;
    gain = 1.0f;
    lastGr = 0.0f;
}

void CashLimit::onParameterChanged (int, float)
{
    const int next = std::max (8, static_cast<int> (param ("lookahead") * 0.001f * static_cast<float> (sampleRate)));
    if (next == lookahead || sampleRate < 1000.0)
        return;
    lookahead = next;
    delayL.prepare (lookahead + 8);
    delayR.prepare (lookahead + 8);
    peakWindow.assign (static_cast<size_t> (lookahead), 0.0f);
    windowWrite = 0;
}

void CashLimit::processImpl (juce::AudioBuffer<float>& buffer)
{
    const float ceiling = dsp::dbToGain (param ("ceiling"));
    const float releaseCoeff = std::exp (-1.0f / std::max (1.0f, static_cast<float> (sampleRate) * param ("release") * 0.001f));
    const float attackMs = param ("attack");
    const float attackCoeff = attackMs <= 0.06f
        ? 0.0f
        : std::exp (-1.0f / std::max (1.0f, static_cast<float> (sampleRate) * attackMs * 0.001f));
    const bool truePeak = param ("truePeak") >= 0.5f;
    const float inGain = dsp::dbToGain (param ("input"));
    const float outGain = dsp::dbToGain (param ("output"));
    const float link = param ("link");
    const int style = static_cast<int> (param ("style") + 0.5f);
    float maxGr = 0.0f;
    float prevL = 0.0f, prevR = 0.0f;
    float gainL = gain;
    float gainR = gain;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float inL = buffer.getSample (0, i) * inGain;
        const float inR = (buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : inL) * inGain;
        float peakL = std::abs (inL);
        float peakR = std::abs (inR);
        if (truePeak)
        {
            peakL = std::max (peakL, std::abs (0.5f * (inL + prevL)));
            peakR = std::max (peakR, std::abs (0.5f * (inR + prevR)));
        }
        prevL = inL;
        prevR = inR;
        const float linked = std::max (peakL, peakR);
        const float peak = linked * link + std::max (peakL, peakR) * (1.0f - link);

        peakWindow[static_cast<size_t> (windowWrite)] = peak;
        windowWrite = (windowWrite + 1) % std::max (1, lookahead);
        float windowPeak = 0.0f;
        for (float p : peakWindow)
            windowPeak = std::max (windowPeak, p);

        const float needed = windowPeak > ceiling ? ceiling / windowPeak : 1.0f;
        if (needed < gain)
            gain = attackCoeff <= 0.0f ? needed : needed + attackCoeff * (gain - needed);
        else
            gain = needed + releaseCoeff * (gain - needed);

        const float neededL = peakL > ceiling ? ceiling / peakL : 1.0f;
        const float neededR = peakR > ceiling ? ceiling / peakR : 1.0f;
        gainL = link * gain + (1.0f - link) * std::min (gainL, neededL);
        gainR = link * gain + (1.0f - link) * std::min (gainR, neededR);
        if (neededL >= gainL) gainL = neededL + releaseCoeff * (gainL - neededL);
        if (neededR >= gainR) gainR = neededR + releaseCoeff * (gainR - neededR);

        delayL.push (inL);
        delayR.push (inR);
        float outL = delayL.readInt (lookahead) * (link >= 0.999f ? gain : gainL);
        float outR = delayR.readInt (lookahead) * (link >= 0.999f ? gain : gainR);
        if (style == 1)
        {
            outL = std::tanh (outL * 1.08f) / std::tanh (1.08f) * 0.98f;
            outR = std::tanh (outR * 1.08f) / std::tanh (1.08f) * 0.98f;
        }
        else if (style == 2)
        {
            outL = dsp::clamp (outL, -ceiling, ceiling);
            outR = dsp::clamp (outR, -ceiling, ceiling);
        }
        buffer.setSample (0, i, dsp::clamp (outL, -ceiling, ceiling) * outGain);
        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, i, dsp::clamp (outR, -ceiling, ceiling) * outGain);

        maxGr = std::max (maxGr, -dsp::gainToDb (std::max (gain, 1.0e-6f)));
    }

    lastGr = maxGr;
    setGainReductionDb (lastGr);
}

} // namespace cash
