#include "cash/dsp/CashModules.h"

namespace cash
{

std::vector<ParamDesc> CashTune::parameterLayout() const
{
    static const char* keys[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* scales[] = { "Chromatic", "Major", "Minor", "Penta", "Blues", "Dorian" };
    return {
        { "key", "Key", ParamType::Choice, 0.0f, 11.0f, 0.0f, 1.0f, "", keys, 12 },
        { "scale", "Scale", ParamType::Choice, 0.0f, 5.0f, 1.0f, 1.0f, "", scales, 6 },
        { "retune", "Retune", ParamType::Float, 0.0f, 1.0f, 0.55f, 0.01f, "" },
        { "humanize", "Humanize", ParamType::Float, 0.0f, 1.0f, 0.25f, 0.01f, "" },
        { "amount", "Amount", ParamType::Float, 0.0f, 1.0f, 1.0f, 0.01f, "" },
        { "formant", "Formant", ParamType::Float, 0.0f, 1.0f, 0.7f, 0.01f, "" },
        { "transpose", "Transpose", ParamType::Float, -12.0f, 12.0f, 0.0f, 1.0f, "st" },
        { "fine", "Fine", ParamType::Float, -50.0f, 50.0f, 0.0f, 0.1f, "ct" },
        { "speed", "Speed", ParamType::Float, 0.25f, 2.0f, 1.0f, 0.01f, "" },
        { "output", "Output", ParamType::Float, -12.0f, 12.0f, 0.0f, 0.1f, "dB" },
    };
}

int CashTune::latencySamples() const
{
    return static_cast<int> (sampleRate * 0.012);
}

void CashTune::prepareImpl()
{
    const int yinSize = 1024;
    yinBuffer.assign (static_cast<size_t> (yinSize), 0.0f);
    yinDiff.assign (static_cast<size_t> (yinSize / 2), 0.0f);
    history.assign (static_cast<size_t> (yinSize), 0.0f);
    historyWrite = 0;
    detectHop = 0;
    detectedHz = currentHz = targetHz = 0.0f;
    phase = 0.0f;
    shiftDelay.prepare (static_cast<int> (sampleRate * 0.05) + 16);
}

void CashTune::resetImpl()
{
    std::fill (yinBuffer.begin(), yinBuffer.end(), 0.0f);
    std::fill (history.begin(), history.end(), 0.0f);
    historyWrite = 0;
    detectHop = 0;
    detectedHz = currentHz = targetHz = 0.0f;
    phase = 0.0f;
    shiftDelay.reset();
}

float CashTune::detectPitch (const float* data, int n)
{
    const int half = n / 2;
    for (int tau = 0; tau < half; ++tau)
    {
        float sum = 0.0f;
        for (int i = 0; i < half; ++i)
        {
            const float d = data[i] - data[i + tau];
            sum += d * d;
        }
        yinDiff[static_cast<size_t> (tau)] = sum;
    }

    yinDiff[0] = 1.0f;
    float running = 0.0f;
    for (int tau = 1; tau < half; ++tau)
    {
        running += yinDiff[static_cast<size_t> (tau)];
        yinDiff[static_cast<size_t> (tau)] *= static_cast<float> (tau) / std::max (running, 1.0e-12f);
    }

    const int minTau = std::max (2, static_cast<int> (sampleRate / 800.0));
    const int maxTau = std::min (half - 2, static_cast<int> (sampleRate / 70.0));
    int best = -1;
    for (int tau = minTau; tau < maxTau; ++tau)
    {
        if (yinDiff[static_cast<size_t> (tau)] < 0.15f)
        {
            while (tau + 1 < maxTau && yinDiff[static_cast<size_t> (tau + 1)] < yinDiff[static_cast<size_t> (tau)])
                ++tau;
            best = tau;
            break;
        }
    }
    if (best < 0)
        return 0.0f;

    const float s0 = yinDiff[static_cast<size_t> (best - 1)];
    const float s1 = yinDiff[static_cast<size_t> (best)];
    const float s2 = yinDiff[static_cast<size_t> (best + 1)];
    const float denom = 2.0f * (2.0f * s1 - s2 - s0);
    const float shift = std::abs (denom) > 1.0e-9f ? (s2 - s0) / denom : 0.0f;
    return static_cast<float> (sampleRate) / (static_cast<float> (best) + shift);
}

float CashTune::quantizeHz (float hz) const
{
    if (hz < 70.0f)
        return hz;
    const int key = static_cast<int> (param ("key") + 0.5f);
    const int scale = static_cast<int> (param ("scale") + 0.5f);
    static const int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int minor[7] = { 0, 2, 3, 5, 7, 8, 10 };
    static const int penta[5] = { 0, 2, 4, 7, 9 };
    static const int blues[6] = { 0, 3, 5, 6, 7, 10 };
    static const int dorian[7] = { 0, 2, 3, 5, 7, 9, 10 };
    const float midi = dsp::hzToMidi (hz);
    float best = midi;
    float bestDist = 99.0f;
    for (int oct = -1; oct <= 1; ++oct)
    {
        int count = 7;
        const int* degrees = major;
        if (scale == 0) { count = 12; degrees = nullptr; }
        else if (scale == 2) degrees = minor;
        else if (scale == 3) { count = 5; degrees = penta; }
        else if (scale == 4) { count = 6; degrees = blues; }
        else if (scale == 5) degrees = dorian;
        for (int i = 0; i < count; ++i)
        {
            const int degree = degrees == nullptr ? i : degrees[i];
            const float candidate = static_cast<float> (std::round (midi / 12.0f) * 12.0 + key + degree + oct * 12);
            const float dist = std::abs (candidate - midi);
            if (dist < bestDist)
            {
                bestDist = dist;
                best = candidate;
            }
        }
    }
    const float shifted = best + param ("transpose") + param ("fine") * 0.01f;
    return dsp::midiToHz (shifted);
}

void CashTune::processImpl (juce::AudioBuffer<float>& buffer)
{
    const float retune = param ("retune");
    const float humanize = param ("humanize");
    const float amount = param ("amount");
    const float formant = param ("formant");
    const int n = static_cast<int> (history.size());

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            mono += buffer.getSample (ch, i);
        mono /= static_cast<float> (buffer.getNumChannels());

        history[static_cast<size_t> (historyWrite)] = mono;
        historyWrite = (historyWrite + 1) % n;
        shiftDelay.push (mono);

        if (++detectHop >= 256)
        {
            detectHop = 0;
            for (int k = 0; k < n; ++k)
                yinBuffer[static_cast<size_t> (k)] = history[static_cast<size_t> ((historyWrite + k) % n)];
            detectedHz = detectPitch (yinBuffer.data(), n);
            if (detectedHz > 70.0f)
            {
                targetHz = quantizeHz (detectedHz);
                if (currentHz < 70.0f)
                    currentHz = detectedHz;
            }
        }

        if (detectedHz > 70.0f && currentHz > 70.0f)
        {
            const float speed = (0.002f + retune * 0.08f) * param ("speed");
            const float human = 1.0f - humanize * 0.45f;
            currentHz += (targetHz - currentHz) * speed * human;
        }

        float ratio = 1.0f;
        if (detectedHz > 70.0f && currentHz > 70.0f)
            ratio = dsp::clamp (currentHz / detectedHz, 0.5f, 2.0f);
        ratio = 1.0f + (ratio - 1.0f) * amount;

        // Dual-tap delay pitch shift. Formant control blends a short unshifted tap
        // so vocal resonances stay closer to the source.
        phase += (ratio - 1.0f);
        const float window = 0.012f * static_cast<float> (sampleRate);
        if (phase > window) phase -= window;
        if (phase < 0.0f) phase += window;
        const float phase2 = std::fmod (phase + window * 0.5f, window);
        const float w1 = 0.5f - 0.5f * std::cos (2.0f * dsp::kPi * phase / window);
        const float w2 = 1.0f - w1;
        const float shifted = shiftDelay.read (phase + 2.0f) * w1 + shiftDelay.read (phase2 + 2.0f) * w2;
        const float dry = shiftDelay.read (2.0f);
        const float y = shifted * (1.0f - formant * 0.25f) + dry * (formant * 0.25f);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float in = buffer.getSample (ch, i);
            buffer.setSample (ch, i, (in * (1.0f - amount) + (in - mono + y) * amount) * dsp::dbToGain (param ("output")));
        }
    }
    setGainReductionDb (0.0f);
    setTelemetryExtra (0, detectedHz);
    setTelemetryExtra (1, targetHz);
    setTelemetryExtra (2, currentHz);
    const float cents = (detectedHz > 70.0f && targetHz > 70.0f)
                            ? 1200.0f * std::log2 (detectedHz / targetHz)
                            : 0.0f;
    setTelemetryExtra (3, cents);
}

} // namespace cash
