#include "cash/dsp/CashModules.h"
#include "cash/dsp/CashRackEngine.h"

#include <juce_dsp/juce_dsp.h>

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace
{
int failures = 0;

void check (bool condition, const std::string& message)
{
    if (! condition)
    {
        ++failures;
        std::cerr << "FAIL: " << message << std::endl;
    }
    else
    {
        std::cout << "PASS: " << message << std::endl;
    }
}

bool finiteBuffer (const juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (! std::isfinite (buffer.getSample (ch, i)))
                return false;
    return true;
}

void fillTone (juce::AudioBuffer<float>& buffer, double sr, float freq, float amp, int startSample)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float s = amp * std::sin (2.0f * juce::MathConstants<float>::pi * freq * static_cast<float> (startSample + i) / static_cast<float> (sr));
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, s);
    }
}

float rms (const juce::AudioBuffer<float>& buffer)
{
    double sum = 0.0;
    int n = 0;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float x = buffer.getSample (ch, i);
            sum += static_cast<double> (x * x);
            ++n;
        }
    return static_cast<float> (std::sqrt (sum / std::max (1, n)));
}

float bandEnergy (const std::vector<float>& mono, double sr, float f0, float f1)
{
    const int n = 4096;
    juce::dsp::FFT fft (12);
    std::vector<float> work (static_cast<size_t> (n * 2), 0.0f);
    const int count = std::min (n, static_cast<int> (mono.size()));
    for (int i = 0; i < count; ++i)
    {
        const float w = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * static_cast<float> (i) / static_cast<float> (count - 1));
        work[static_cast<size_t> (i)] = mono[static_cast<size_t> (i)] * w;
    }
    fft.performFrequencyOnlyForwardTransform (work.data());
    const int i0 = juce::jlimit (1, n / 2 - 1, static_cast<int> (f0 * n / sr));
    const int i1 = juce::jlimit (i0, n / 2 - 1, static_cast<int> (f1 * n / sr));
    double sum = 0.0;
    for (int i = i0; i <= i1; ++i)
        sum += work[static_cast<size_t> (i)];
    return static_cast<float> (sum / std::max (1, i1 - i0 + 1));
}

std::vector<float> renderModule (cash::CashModule& module, double sr, int blocks, float freq, float amp)
{
    module.prepare (sr, 256, 2);
    std::vector<float> out;
    juce::AudioBuffer<float> buffer (2, 256);
    int sample = 0;
    for (int b = 0; b < blocks; ++b)
    {
        fillTone (buffer, sr, freq, amp, sample);
        module.process (buffer);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            out.push_back (0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i)));
        sample += buffer.getNumSamples();
    }
    return out;
}

void testAllModules()
{
    const double rates[] = { 44100.0, 48000.0, 96000.0 };
    for (const auto& id : cash::allModuleIds())
    {
        for (double sr : rates)
        {
            auto module = cash::createModule (id);
            check (module != nullptr, id + " factory");
            module->prepare (sr, 128, 2);
            juce::AudioBuffer<float> buffer (2, 128);
            bool ok = true;
            int sample = 0;
            for (int b = 0; b < 24; ++b)
            {
                fillTone (buffer, sr, 220.0f, 0.2f, sample);
                module->process (buffer);
                ok = ok && finiteBuffer (buffer);
                sample += 128;
            }
            check (ok, id + " finite at " + std::to_string (static_cast<int> (sr)));

            fillTone (buffer, sr, 220.0f, 0.2f, sample);
            module->process (buffer);
            const float before = buffer.getSample (0, 127);
            module->setBypassed (true);
            fillTone (buffer, sr, 220.0f, 0.2f, sample + 128);
            module->process (buffer);
            const float after = buffer.getSample (0, 0);
            check (std::abs (after - before) < 0.75f, id + " bypass transition stays bounded");
        }
    }
}

void bypassTune (cash::CashRackEngine& engine)
{
    for (int i = 0; i < engine.getNumSlots(); ++i)
        if (std::string (engine.getSlot (i)->moduleId()) == "CashTune")
            engine.setSlotBypass (i, true);
}

std::vector<float> renderRack (cash::CashRackEngine& engine, double sr, int blocks, float amp)
{
    engine.prepare (sr, 256, 2);
    engine.setTempoBpm (132.0);
    std::vector<float> out;
    juce::AudioBuffer<float> buffer (2, 256);
    int sample = 0;
    for (int b = 0; b < blocks; ++b)
    {
        // Harmonic vocal-like tone, little sibilance, so the lead curve is EQ-dominated.
        for (int i = 0; i < 256; ++i)
        {
            const float t = static_cast<float> (sample + i) / static_cast<float> (sr);
            const float s = amp * (0.40f * std::sin (2.0f * juce::MathConstants<float>::pi * 150.0f * t)
                                   + 0.22f * std::sin (2.0f * juce::MathConstants<float>::pi * 300.0f * t)
                                   + 0.16f * std::sin (2.0f * juce::MathConstants<float>::pi * 550.0f * t)
                                   + 0.12f * std::sin (2.0f * juce::MathConstants<float>::pi * 1000.0f * t)
                                   + 0.03f * std::sin (2.0f * juce::MathConstants<float>::pi * 4000.0f * t)
                                   + 0.025f * std::sin (2.0f * juce::MathConstants<float>::pi * 8000.0f * t));
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s);
        }
        engine.process (buffer);
        for (int i = 0; i < 256; ++i)
            out.push_back (0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i)));
        sample += 256;
    }
    return out;
}

void testLeadPreset()
{
    cash::CashRackEngine engine;
    engine.loadPreset (cash::RackPreset::CashLead);
    bypassTune (engine);
    engine.setVerbSend (0.0f);
    engine.setDelaySend (0.0f);

    auto wet = renderRack (engine, 48000.0, 80, 0.12f);
    check (! wet.empty() && std::isfinite (wet.back()), "Cash Lead renders finite audio");

    // Compare against a dry render of the same generator by measuring relative band energy
    // after level-matching the 400-1500 Hz region.
    std::vector<float> dry;
    int sample = 0;
    for (int b = 0; b < 80; ++b)
    {
        for (int i = 0; i < 256; ++i)
        {
            const float t = static_cast<float> (sample + i) / 48000.0f;
            dry.push_back (0.12f * (0.40f * std::sin (2.0f * juce::MathConstants<float>::pi * 150.0f * t)
                                    + 0.22f * std::sin (2.0f * juce::MathConstants<float>::pi * 300.0f * t)
                                    + 0.16f * std::sin (2.0f * juce::MathConstants<float>::pi * 550.0f * t)
                                    + 0.12f * std::sin (2.0f * juce::MathConstants<float>::pi * 1000.0f * t)
                                    + 0.03f * std::sin (2.0f * juce::MathConstants<float>::pi * 4000.0f * t)
                                    + 0.025f * std::sin (2.0f * juce::MathConstants<float>::pi * 8000.0f * t)));
        }
        sample += 256;
    }

    const int offset = 4096;
    std::vector<float> dryTail (dry.begin() + offset, dry.begin() + offset + 4096);
    std::vector<float> wetTail (wet.begin() + offset, wet.begin() + offset + 4096);
    const float dryMid = bandEnergy (dryTail, 48000.0, 400.0f, 1500.0f);
    const float wetMid = bandEnergy (wetTail, 48000.0, 400.0f, 1500.0f);
    const float match = dryMid / std::max (wetMid, 1.0e-9f);

    auto rel = [&] (float f0, float f1)
    {
        const float d = bandEnergy (dryTail, 48000.0, f0, f1);
        const float w = bandEnergy (wetTail, 48000.0, f0, f1) * match;
        return 20.0f * std::log10 (std::max (w, 1.0e-9f) / std::max (d, 1.0e-9f));
    };

    const float low = rel (120.0f, 180.0f);
    const float mud = rel (500.0f, 620.0f);
    const float air = rel (7000.0f, 10000.0f);
    std::cout << "Lead curve dB  150Hz=" << low << "  550Hz=" << mud
              << "  4k=" << rel (3500.0f, 5000.0f)
              << "  8k=" << air << std::endl;
    check (low > 1.5f && low < 10.0f, "Cash Lead lifts the 150 Hz body");
    check (mud < low - 1.0f, "Cash Lead keeps 550 Hz below the 150 Hz lift");
    check (air > 1.0f && air < 12.0f, "Cash Lead lifts presence/air");

    // Dynamics: loud and quiet phrases should come out closer together than they went in.
    cash::CashRackEngine dyn;
    dyn.loadPreset (cash::RackPreset::CashLead);
    bypassTune (dyn);
    dyn.setVerbSend (0.0f);
    dyn.setDelaySend (0.0f);
    dyn.prepare (48000.0, 256, 2);
    std::vector<float> inRms, outRms;
    juce::AudioBuffer<float> buffer (2, 256);
    for (int block = 0; block < 120; ++block)
    {
        const float amp = (block / 20) % 2 == 0 ? 0.04f : 0.25f;
        fillTone (buffer, 48000.0, 180.0f, amp, block * 256);
        const float in = rms (buffer);
        dyn.process (buffer);
        if (block > 24 && (block % 20) >= 8)
        {
            inRms.push_back (in);
            outRms.push_back (rms (buffer));
        }
    }
    auto dbStd = [] (const std::vector<float>& v)
    {
        std::vector<float> db;
        db.reserve (v.size());
        for (float x : v)
            db.push_back (20.0f * std::log10 (std::max (x, 1.0e-6f)));
        double mean = 0.0;
        for (float x : db) mean += x;
        mean /= std::max<size_t> (1, db.size());
        double var = 0.0;
        for (float x : db) var += (x - mean) * (x - mean);
        return std::sqrt (var / std::max<size_t> (1, db.size()));
    };
    const double inSpread = dbStd (inRms);
    const double outSpread = dbStd (outRms);
    std::cout << "Lead level spread dB  in=" << inSpread << "  out=" << outSpread << std::endl;
    check (outSpread < inSpread * 0.85, "Cash Lead reduces level spread");
}

void testAdlibPreset()
{
    cash::CashRackEngine engine;
    engine.loadPreset (cash::RackPreset::CashAdlibs);
    bypassTune (engine);
    engine.prepare (48000.0, 256, 2);

    auto measure = [&] (float freq)
    {
        juce::AudioBuffer<float> buffer (2, 256);
        double energy = 0.0;
        for (int b = 0; b < 40; ++b)
        {
            fillTone (buffer, 48000.0, freq, 0.15f, b * 256);
            engine.process (buffer);
            if (b > 10)
                energy += rms (buffer);
        }
        return static_cast<float> (energy);
    };

    const float mid = measure (1000.0f);
    engine.reset();
    const float low = measure (120.0f);
    engine.reset();
    const float high = measure (10000.0f);
    std::cout << "Adlib band energy  120Hz=" << low << "  1k=" << mid << "  10k=" << high << std::endl;
    check (low < mid * 0.45f, "Cash Adlibs attenuate low frequencies");
    check (high < mid * 0.55f, "Cash Adlibs roll off above the telephone band");

    engine.reset();
    juce::AudioBuffer<float> buffer (2, 256);
    double side = 0.0, midE = 0.0;
    for (int b = 0; b < 50; ++b)
    {
        fillTone (buffer, 48000.0, 800.0f, 0.12f, b * 256);
        engine.process (buffer);
        if (b > 12)
        {
            for (int i = 0; i < 256; ++i)
            {
                const float l = buffer.getSample (0, i);
                const float r = buffer.getSample (1, i);
                const float m = 0.5f * (l + r);
                const float s = 0.5f * (l - r);
                midE += m * m;
                side += s * s;
            }
        }
    }
    check (side > midE * 0.01, "Cash Adlibs create stereo side energy from a mono source");

    engine.reset();
    float tail = 0.0f;
    for (int b = 0; b < 30; ++b)
    {
        fillTone (buffer, 48000.0, 700.0f, 0.15f, b * 256);
        engine.process (buffer);
    }
    for (int b = 0; b < 80; ++b)
    {
        buffer.clear();
        engine.process (buffer);
        if (b > 20)
            tail += rms (buffer);
    }
    check (tail > 0.01f, "Cash Adlibs leave an audible reverb tail");
}

void testRackPresetSwitch()
{
    cash::CashRackEngine engine;
    engine.prepare (48000.0, 256, 2);
    juce::AudioBuffer<float> buffer (2, 256);
    fillTone (buffer, 48000.0, 220.0f, 0.1f, 0);
    engine.process (buffer);
    engine.loadPreset (cash::RackPreset::CashThrows);
    engine.prepare (48000.0, 256, 2);
    fillTone (buffer, 48000.0, 220.0f, 0.1f, 256);
    engine.process (buffer);
    check (finiteBuffer (buffer), "Cash Rack preset switch stays finite");
}
}

int main()
{
    testAllModules();
    testLeadPreset();
    testAdlibPreset();
    testRackPresetSwitch();
    if (failures != 0)
    {
        std::cerr << failures << " checks failed" << std::endl;
        return 1;
    }
    std::cout << "All Cash DSP checks passed" << std::endl;
    return 0;
}
