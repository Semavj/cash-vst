#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cash::dsp
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kMinusInfDb = -100.0f;

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float gain) noexcept
{
    return 20.0f * std::log10 (std::max (gain, 1.0e-12f));
}

inline float clamp (float v, float lo, float hi) noexcept
{
    return std::min (hi, std::max (lo, v));
}

inline float flushDenormal (float x) noexcept
{
    return std::abs (x) < 1.0e-20f ? 0.0f : x;
}

inline float sanitize (float x) noexcept
{
    return std::isfinite (x) ? x : 0.0f;
}

inline float midiToHz (float midi) noexcept
{
    return 440.0f * std::pow (2.0f, (midi - 69.0f) / 12.0f);
}

inline float hzToMidi (float hz) noexcept
{
    return 69.0f + 12.0f * std::log2 (std::max (hz, 1.0f) / 440.0f);
}

struct Smoothed
{
    float current = 0.0f;
    float target = 0.0f;
    float coeff = 0.0f;

    void prepare (double sampleRate, float timeMs, float initial = 0.0f) noexcept
    {
        const float samples = std::max (1.0f, static_cast<float> (sampleRate) * timeMs * 0.001f);
        coeff = 1.0f - std::exp (-1.0f / samples);
        current = target = initial;
    }

    void setTarget (float v) noexcept { target = v; }
    void snap (float v) noexcept { current = target = v; }

    float next() noexcept
    {
        current += coeff * (target - current);
        return current;
    }

    float peek() const noexcept { return current; }
};

struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    void setIdentity() noexcept
    {
        b0 = 1.0f;
        b1 = b2 = a1 = a2 = 0.0f;
    }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = flushDenormal (b1 * x - a1 * y + z2);
        z2 = flushDenormal (b2 * x - a2 * y);
        return y;
    }

    void setLowpass (double sr, float freq, float q) noexcept
    {
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f - cosw) * 0.5f) / a0;
        b1 = (1.0f - cosw) / a0;
        b2 = b0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setHighpass (double sr, float freq, float q) noexcept
    {
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f + cosw) * 0.5f) / a0;
        b1 = -(1.0f + cosw) / a0;
        b2 = b0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setBandpass (double sr, float freq, float q) noexcept
    {
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha;
        b0 = alpha / a0;
        b1 = 0.0f;
        b2 = -alpha / a0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setPeak (double sr, float freq, float q, float gainDb) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * cosw) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * cosw) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    void setLowShelf (double sr, float freq, float q, float gainDb) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
        const float a0 = (A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha)) / a0;
        b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw)) / a0;
        b2 = (A * ((A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha)) / a0;
        a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cosw)) / a0;
        a2 = ((A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha) / a0;
    }

    void setHighShelf (double sr, float freq, float q, float gainDb) noexcept
    {
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * clamp (freq, 10.0f, static_cast<float> (sr * 0.45)) / static_cast<float> (sr);
        const float cosw = std::cos (w0);
        const float sinw = std::sin (w0);
        const float alpha = sinw / (2.0f * std::max (q, 0.05f));
        const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
        const float a0 = (A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha)) / a0;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw)) / a0;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha)) / a0;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosw)) / a0;
        a2 = ((A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha) / a0;
    }
};

struct EnvelopeFollower
{
    float env = 0.0f;
    float attack = 0.0f;
    float release = 0.0f;

    void prepare (double sr, float attackMs, float releaseMs) noexcept
    {
        setTimes (sr, attackMs, releaseMs);
        env = 0.0f;
    }

    void setTimes (double sr, float attackMs, float releaseMs) noexcept
    {
        attack = std::exp (-1.0f / std::max (1.0f, static_cast<float> (sr) * attackMs * 0.001f));
        release = std::exp (-1.0f / std::max (1.0f, static_cast<float> (sr) * releaseMs * 0.001f));
    }

    float process (float x) noexcept
    {
        const float rect = std::abs (x);
        const float coeff = rect > env ? attack : release;
        env = flushDenormal (coeff * env + (1.0f - coeff) * rect);
        return env;
    }

    void reset() noexcept { env = 0.0f; }
};

struct DcBlocker
{
    float x1 = 0.0f, y1 = 0.0f;
    float r = 0.995f;

    void prepare (double sr) noexcept
    {
        r = 1.0f - (2.0f * kPi * 12.0f / static_cast<float> (sr));
        reset();
    }

    void reset() noexcept { x1 = y1 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = flushDenormal (y);
        return y1;
    }
};

struct DelayLine
{
    std::vector<float> buf;
    int write = 0;

    void prepare (int maxSamples)
    {
        buf.assign (static_cast<size_t> (std::max (4, maxSamples)), 0.0f);
        write = 0;
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        write = 0;
    }

    void push (float x) noexcept
    {
        if (buf.empty())
            return;
        buf[static_cast<size_t> (write)] = x;
        write = (write + 1) % static_cast<int> (buf.size());
    }

    float read (float delaySamples) const noexcept
    {
        if (buf.empty())
            return 0.0f;
        const int n = static_cast<int> (buf.size());
        const float d = clamp (delaySamples, 1.0f, static_cast<float> (n - 2));
        float readPos = static_cast<float> (write) - d;
        while (readPos < 0.0f)
            readPos += static_cast<float> (n);
        const int i0 = static_cast<int> (readPos) % n;
        const int i1 = (i0 + 1) % n;
        const float frac = readPos - std::floor (readPos);
        return buf[static_cast<size_t> (i0)] * (1.0f - frac) + buf[static_cast<size_t> (i1)] * frac;
    }

    float readInt (int delaySamples) const noexcept
    {
        if (buf.empty())
            return 0.0f;
        const int n = static_cast<int> (buf.size());
        int idx = write - std::max (1, delaySamples);
        while (idx < 0)
            idx += n;
        return buf[static_cast<size_t> (idx % n)];
    }
};

inline float softClip (float x) noexcept
{
    return std::tanh (x);
}

inline float tubeShape (float x, float drive) noexcept
{
    const float g = 1.0f + drive * 8.0f;
    const float y = x * g;
    const float asym = y + 0.12f * y * y;
    return std::tanh (asym) / std::tanh (g * 0.7f + 0.2f);
}

inline void measurePeaks (const juce::AudioBuffer<float>& buffer, float& peakL, float& peakR) noexcept
{
    peakL = peakR = 0.0f;
    if (buffer.getNumChannels() > 0)
        peakL = buffer.getMagnitude (0, 0, buffer.getNumSamples());
    if (buffer.getNumChannels() > 1)
        peakR = buffer.getMagnitude (1, 0, buffer.getNumSamples());
    else
        peakR = peakL;
}

} // namespace cash::dsp
