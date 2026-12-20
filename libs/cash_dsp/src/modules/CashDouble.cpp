#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashDouble::parameterLayout() const
{
    return {
        { "voices", "Voices", ParamType::Float, 1.0f, 2.0f, 2.0f, 1.0f, "" },
        { "detune", "Detune", ParamType::Float, 0.0f, 25.0f, 9.0f, 0.1f, "ct" },
        { "delay", "Offset", ParamType::Float, 4.0f, 40.0f, 18.0f, 0.1f, "ms" },
        { "width", "Width", ParamType::Float, 0.0f, 2.0f, 1.0f, 0.01f, "" },
        { "panRate", "Pan Rate", ParamType::Float, 0.0f, 4.0f, 0.0f, 0.01f, "Hz" },
        { "panDepth", "Pan Depth", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 0.35f, 0.01f, "" },
        { "tone", "Tone", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
        { "spread", "Spread", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "feedback", "Feedback", ParamType::Float, 0.0f, 0.6f, 0.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
    };
}

void CashDouble::prepareImpl()
{
    const int maxDelay = static_cast<int> (sampleRate * 0.08) + 8;
    delayL.prepare (maxDelay);
    delayR.prepare (maxDelay);
    dirty = true;
}

void CashDouble::resetImpl()
{
    delayL.reset();
    delayR.reset();
    tone[0].reset();
    tone[1].reset();
    phaseA = 0.0f;
    phaseB = 0.37f;
    panPhase = 0.0f;
}

void CashDouble::onParameterChanged (int, float) { dirty = true; }

void CashDouble::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
    {
        const float toneAmt = param ("tone");
        for (int ch = 0; ch < 2; ++ch)
        {
            if (std::abs (toneAmt) < 0.001f)
                tone[ch].setIdentity();
            else if (toneAmt >= 0.0f)
                tone[ch].setHighShelf (sampleRate, 3200.0f, 0.7f, toneAmt * 5.0f);
            else
                tone[ch].setLowShelf (sampleRate, 420.0f, 0.7f, -toneAmt * 4.0f);
        }
        dirty = false;
    }

    const float detune = param ("detune");
    const float offsetMs = param ("delay");
    const float width = param ("width");
    const float panRate = param ("panRate");
    const float panDepth = param ("panDepth");
    const float mix = param ("mix");
    const float voices = param ("voices");
    const float spread = param ("spread");
    const float feedback = param ("feedback");
    const float outGain = dsp::dbToGain (param ("output"));
    const float modHzA = 0.18f + detune * 0.01f;
    const float modHzB = 0.23f + detune * 0.012f;
    const float modDepth = 0.4f + detune * 0.08f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float inL = buffer.getSample (0, i);
        const float inR = buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : inL;
        const float mono = 0.5f * (inL + inR);
        delayL.push (mono);
        delayR.push (mono);

        const float modA = std::sin (2.0f * dsp::kPi * phaseA) * modDepth;
        const float modB = std::sin (2.0f * dsp::kPi * phaseB) * modDepth;
        phaseA += modHzA / static_cast<float> (sampleRate);
        phaseB += modHzB / static_cast<float> (sampleRate);
        if (phaseA >= 1.0f) phaseA -= 1.0f;
        if (phaseB >= 1.0f) phaseB -= 1.0f;

        const float dA = (offsetMs + modA) * 0.001f * static_cast<float> (sampleRate);
        const float dB = (offsetMs * (1.17f + spread * 0.35f) + 3.0f + spread * 6.0f + modB) * 0.001f * static_cast<float> (sampleRate);
        float voiceL = tone[0].process (delayL.read (std::max (1.0f, dA)));
        float voiceR = tone[1].process (delayR.read (std::max (1.0f, dB)));
        if (voices < 1.5f)
            voiceR = voiceL;
        if (feedback > 0.001f)
        {
            delayL.push (mono + voiceR * feedback);
            delayR.push (mono + voiceL * feedback);
        }

        float wetL = inL * 0.7f + voiceL * 0.8f;
        float wetR = inR * 0.7f + voiceR * 0.8f;
        const float mid = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * width;
        wetL = mid + side;
        wetR = mid - side;

        if (panDepth > 0.001f && panRate > 0.001f)
        {
            const float pan = std::sin (2.0f * dsp::kPi * panPhase) * panDepth;
            panPhase += panRate / static_cast<float> (sampleRate);
            if (panPhase >= 1.0f) panPhase -= 1.0f;
            const float gL = std::cos ((pan + 1.0f) * 0.25f * dsp::kPi);
            const float gR = std::sin ((pan + 1.0f) * 0.25f * dsp::kPi);
            wetL *= gL * 1.414f;
            wetR *= gR * 1.414f;
        }

        buffer.setSample (0, i, (inL * (1.0f - mix) + wetL * mix) * outGain);
        if (buffer.getNumChannels() > 1)
            buffer.setSample (1, i, (inR * (1.0f - mix) + wetR * mix) * outGain);
    }
    float corr = 0.0f, ll = 0.0f, rr = 0.0f;
    if (buffer.getNumChannels() > 1)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float l = buffer.getSample (0, i);
            const float r = buffer.getSample (1, i);
            corr += l * r;
            ll += l * l;
            rr += r * r;
        }
        corr /= std::sqrt (std::max (ll * rr, 1.0e-12f));
    }
    setGainReductionDb (0.0f);
    setTelemetryExtra (0, corr);
    setTelemetryExtra (1, param ("width"));
}

} // namespace cash
