#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashSat::parameterLayout() const
{
    static const char* characters[] = { "Tube", "Tape", "Exciter", "Lo-Fi", "Console", "Fuzz" };
    static const char* os[] = { "Off", "2x", "4x" };
    return {
        { "drive", "Drive", ParamType::Float, 0.0f, 1.0f, 0.25f, 0.01f, "" },
        { "character", "Character", ParamType::Choice, 0.0f, 5.0f, 0.0f, 1.0f, "", characters, 6 },
        { "tone", "Tone", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
        { "mix", "Mix", ParamType::Float, 0.0f, 1.0f, 0.35f, 0.01f, "" },
        { "bits", "Bits", ParamType::Float, 4.0f, 16.0f, 12.0f, 1.0f, "" },
        { "downsample", "Rate Div", ParamType::Float, 1.0f, 16.0f, 1.0f, 1.0f, "" },
        { "oversample", "Oversample", ParamType::Choice, 0.0f, 2.0f, 1.0f, 1.0f, "", os, 3 },
        { "input", "Input", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "output", "Output", ParamType::Float, -18.0f, 18.0f, 0.0f, 0.1f, "dB" },
        { "bias", "Bias", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
        { "even", "Even", ParamType::Float, 0.0f, 1.0f, 0.0f, 0.01f, "" },
        { "body", "Body", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
        { "air", "Air", ParamType::Float, -1.0f, 1.0f, 0.0f, 0.01f, "" },
    };
}

int CashSat::latencySamples() const
{
    if (oversampling == nullptr)
        return 0;
    return static_cast<int> (oversampling->getLatencyInSamples());
}

void CashSat::prepareImpl()
{
    osIndex = static_cast<int> (param ("oversample") + 0.5f);
    const size_t stages = osIndex <= 0 ? 0 : static_cast<size_t> (osIndex);
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        static_cast<size_t> (std::max (1, numChannels)),
        stages,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        true, false);
    oversampling->initProcessing (static_cast<size_t> (maxBlockSize));
    dirty = true;
    holdL = holdR = 0.0f;
    holdCount = 0;
    dc[0].prepare (sampleRate);
    dc[1].prepare (sampleRate);
    const int latency = std::max (4, latencySamples() + 8);
    dryDelay[0].prepare (latency);
    dryDelay[1].prepare (latency);
}

void CashSat::resetImpl()
{
    if (oversampling)
        oversampling->reset();
    holdL = holdR = 0.0f;
    holdCount = 0;
    for (int ch = 0; ch < 2; ++ch)
    {
        tone[ch].reset();
        bodyShelf[ch].reset();
        airShelf[ch].reset();
        exciterHp[ch].reset();
        dc[ch].reset();
        dryDelay[ch].reset();
    }
}

void CashSat::onParameterChanged (int, float) { dirty = true; }

void CashSat::processImpl (juce::AudioBuffer<float>& buffer)
{
    if (dirty)
    {
        const float toneAmt = param ("tone");
        const float body = param ("body");
        const float air = param ("air");
        for (int ch = 0; ch < 2; ++ch)
        {
            if (toneAmt >= 0.0f)
                tone[ch].setHighShelf (sampleRate, 3500.0f, 0.7f, toneAmt * 6.0f);
            else
                tone[ch].setLowShelf (sampleRate, 400.0f, 0.7f, -toneAmt * 4.0f);
            bodyShelf[ch].setLowShelf (sampleRate, 220.0f, 0.7f, body * 5.0f);
            airShelf[ch].setHighShelf (sampleRate, 6500.0f, 0.7f, air * 4.0f);
            if (std::abs (body) < 0.001f)
                bodyShelf[ch].setIdentity();
            if (std::abs (air) < 0.001f)
                airShelf[ch].setIdentity();
            exciterHp[ch].setHighpass (sampleRate, 2500.0f, 0.707f);
        }
        dirty = false;
    }

    auto& dry = scratch();
    const float inGain = dsp::dbToGain (param ("input"));
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        dry.copyFrom (ch, 0, buffer, ch, 0, buffer.getNumSamples());
        buffer.applyGain (ch, 0, buffer.getNumSamples(), inGain);
    }

    auto processBlock = [&] (juce::dsp::AudioBlock<float>& block, double sr)
    {
        const float drive = param ("drive");
        const int character = static_cast<int> (param ("character") + 0.5f);
        const float bits = param ("bits");
        const int div = std::max (1, static_cast<int> (param ("downsample") + 0.5f));
        const float levels = std::pow (2.0f, bits - 1.0f);
        juce::ignoreUnused (sr);

        for (int i = 0; i < static_cast<int> (block.getNumSamples()); ++i)
        {
            if (character == 3)
            {
                if (holdCount <= 0)
                {
                    holdL = block.getSample (0, i);
                    holdR = block.getNumChannels() > 1 ? block.getSample (1, i) : holdL;
                    holdCount = div;
                }
                --holdCount;
            }

            for (int ch = 0; ch < static_cast<int> (block.getNumChannels()); ++ch)
            {
                float x = block.getSample (ch, i);
                float y = x;
                const float bias = param ("bias");
                const float even = param ("even");
                const float biased = x + bias * 0.18f;
                if (character == 0)
                    y = dsp::tubeShape (biased, drive);
                else if (character == 1)
                    y = std::tanh (biased * (1.0f + drive * 6.0f)) * 0.95f;
                else if (character == 2)
                {
                    const float hp = exciterHp[std::min (ch, 1)].process (biased);
                    y = x + dsp::tubeShape (hp, drive) * drive * 0.8f;
                }
                else if (character == 3)
                {
                    float held = ch == 0 ? holdL : holdR;
                    y = std::round (held * levels) / levels;
                    y = dsp::softClip (y * (1.0f + drive * 2.0f));
                }
                else if (character == 4)
                {
                    y = biased / (1.0f + std::abs (biased) * (0.4f + drive * 1.8f));
                }
                else
                {
                    y = dsp::softClip (biased * (1.5f + drive * 10.0f));
                    y = std::tanh (y * 1.4f);
                }
                y += even * biased * biased * (biased >= 0.0f ? 1.0f : -1.0f) * 0.35f;
                block.setSample (ch, i, y);
            }
        }
    };

    const int requestedOs = static_cast<int> (param ("oversample") + 0.5f);
    if (oversampling && requestedOs == osIndex && osIndex > 0)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto osBlock = oversampling->processSamplesUp (block);
        processBlock (osBlock, sampleRate * (osIndex == 1 ? 2.0 : 4.0));
        oversampling->processSamplesDown (block);
    }
    else
    {
        juce::dsp::AudioBlock<float> block (buffer);
        processBlock (block, sampleRate);
    }

    const float mix = param ("mix");
    const int dryLatency = (oversampling && requestedOs == osIndex && osIndex > 0)
        ? std::max (0, static_cast<int> (std::round (oversampling->getLatencyInSamples())))
        : 0;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        const float* dryPtr = dry.getReadPointer (ch);
        auto& delay = dryDelay[std::min (ch, 1)];
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            delay.push (dryPtr[i]);
            const float alignedDry = dryLatency > 0 ? delay.read (static_cast<float> (dryLatency)) : dryPtr[i];
            const int c = std::min (ch, 1);
            float wet = tone[c].process (data[i]);
            wet = bodyShelf[c].process (wet);
            wet = airShelf[c].process (wet);
            wet = dc[c].process (wet);
            data[i] = (alignedDry * (1.0f - mix) + wet * mix) * dsp::dbToGain (param ("output"));
        }
    }
    setGainReductionDb (0.0f);
}

} // namespace cash
