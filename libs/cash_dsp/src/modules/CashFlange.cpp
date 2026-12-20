#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashFlange::parameterLayout() const
{
    static const char* shapes[] = { "Sine", "Triangle", "Sample" };
    return {
        { "rate", "Rate", ParamType::Float, 0.05f, 5.0f, 0.25f, 0.01f, "Hz" },
        { "depth", "Depth", ParamType::Float, 0.0f, 1.0f, 0.45f, 0.01f, "" },
        { "feedback", "Feedback", ParamType::Float, -0.95f, 0.95f, 0.25f, 0.01f, "" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 0.35f, 0.01f, "" },
        { "stereo", "Stereo", ParamType::Float, 0.0f, 1.0f, 0.5f, 0.01f, "" },
        { "sync", "Tempo Sync", ParamType::Bool, 0.0f, 1.0f, 0.0f, 1.0f, "" },
        { "manual", "Manual", ParamType::Float, 0.2f, 12.0f, 1.2f, 0.01f, "ms" },
        { "tone", "Tone", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
        { "shape", "Shape", ParamType::Choice, 0.0f, 2.0f, 0.0f, 1.0f, "", shapes, 3 },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashFlange::prepareImpl()
{
    const int maxDelay = static_cast<int> (sampleRate * 0.03) + 8;
    delayL.prepare (maxDelay);
    delayR.prepare (maxDelay);
    dirty = true;
}

void CashFlange::resetImpl()
{
    delayL.reset();
    delayR.reset();
    tone[0].reset();
    tone[1].reset();
    lfoPhase = 0.0f;
}

void CashFlange::onParameterChanged (int, float) { dirty = true; }

void CashFlange::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
    {
        const float toneAmt = param ("tone");
        for (int ch = 0; ch < 2; ++ch)
        {
            if (std::abs (toneAmt) < 0.001f)
                tone[ch].setIdentity();
            else if (toneAmt >= 0.0f)
                tone[ch].setHighShelf (sampleRate, 2800.0f, 0.7f, toneAmt * 6.0f);
            else
                tone[ch].setLowShelf (sampleRate, 500.0f, 0.7f, -toneAmt * 5.0f);
        }
        dirty = false;
    }

    float rate = param ("rate");
    if (param ("sync") >= 0.5f)
        rate = static_cast<float> (tempoBpm / 60.0 / 4.0);

    const float depth = param ("depth");
    const float feedback = param ("feedback");
    const float mix = param ("mix");
    const float stereo = param ("stereo");
    const float baseMs = param ("manual");
    const float depthMs = 0.4f + depth * 6.0f;
    const float phaseInc = rate / static_cast<float> (sampleRate);
    const int shape = static_cast<int> (param ("shape") + 0.5f);
    const float outGain = dsp::dbToGain (param ("output"));

    auto lfo = [&] (float phase)
    {
        const float wrapped = phase - std::floor (phase);
        if (shape == 1)
            return wrapped < 0.5f ? wrapped * 2.0f : 2.0f - wrapped * 2.0f;
        if (shape == 2)
            return wrapped < 0.5f ? 0.0f : 1.0f;
        return 0.5f + 0.5f * std::sin (2.0f * dsp::kPi * wrapped);
    };

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float lfoL = lfo (lfoPhase);
        const float lfoR = lfo (lfoPhase + stereo * 0.25f);
        lfoPhase += phaseInc;
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;

        const float dL = (baseMs + depthMs * lfoL) * 0.001f * static_cast<float> (sampleRate);
        const float dR = (baseMs + depthMs * lfoR) * 0.001f * static_cast<float> (sampleRate);

        const float inL = buffer.getSample (0, i);
        const float inR = buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : inL;
        float wetL = tone[0].process (delayL.read (dL));
        float wetR = tone[1].process (delayR.read (dR));
        delayL.push (inL + wetL * feedback);
        delayR.push (inR + wetR * feedback);
        buffer.setSample (0, i, (inL * (1.0f - mix) + wetL * mix) * outGain);
        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, i, (inR * (1.0f - mix) + wetR * mix) * outGain);
    }
    setGainReductionDb (0.0f);
    setTelemetryExtra (0, lfoPhase);
    setTelemetryExtra (1, param ("depth"));
}

} // namespace cash
