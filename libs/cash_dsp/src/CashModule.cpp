#include "cash/dsp/CashModules.h"

#include <cmath>

namespace cash
{

void CashModule::ensureLayout()
{
    if (! layout.empty())
        return;

    layout = parameterLayout();
    values = std::vector<std::atomic<float>> (layout.size());
    for (size_t i = 0; i < layout.size(); ++i)
        values[i].store (layout[i].defaultValue, std::memory_order_relaxed);
}

void CashModule::prepare (double newSampleRate, int newMaxBlock, int newChannels)
{
    ensureLayout();
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 48000.0;
    maxBlockSize = std::max (16, newMaxBlock);
    numChannels = std::max (1, newChannels);
    dryBuffer.setSize (numChannels, maxBlockSize, false, false, true);
    scratchBuffer.setSize (numChannels, maxBlockSize, false, false, true);
    fft = std::make_unique<juce::dsp::FFT> (10);
    fftTime.assign (1024, 0.0f);
    fftWork.assign (2048, 0.0f);
    fftWrite = 0;
    bypassMix.prepare (sampleRate, 8.0f, bypassed.load() ? 0.0f : 1.0f);
    prepareImpl();
    prepared = true;
    reset();
}

void CashModule::reset()
{
    bypassMix.snap (bypassed.load() ? 0.0f : 1.0f);
    resetImpl();
}

void CashModule::process (juce::AudioBuffer<float>& buffer)
{
    ensureLayout();
    if (! prepared)
        prepare (sampleRate, buffer.getNumSamples(), buffer.getNumChannels());

    const int channels = std::min (buffer.getNumChannels(), dryBuffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    if (samples <= 0 || channels <= 0)
        return;

    for (int ch = 0; ch < channels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, samples);

    const bool bypassNow = bypassed.load (std::memory_order_relaxed);
    bypassMix.setTarget (bypassNow ? 0.0f : 1.0f);

    if (! bypassNow || bypassMix.peek() > 0.0001f)
        processImpl (buffer);

    for (int i = 0; i < samples; ++i)
    {
        const float wet = bypassMix.next();
        const float dry = 1.0f - wet;
        for (int ch = 0; ch < channels; ++ch)
        {
            float* out = buffer.getWritePointer (ch);
            const float* dryPtr = dryBuffer.getReadPointer (ch);
            out[i] = dsp::sanitize (out[i] * wet + dryPtr[i] * dry);
        }
    }

    analyseSpectrum (buffer);
    publishMeters (dryBuffer, buffer, meterGr.load (std::memory_order_relaxed));
}

CashTelemetry CashModule::telemetry() const noexcept
{
    CashTelemetry t;
    for (int i = 0; i < CashTelemetry::kSpectrumBins; ++i)
        t.spectrum[i] = spectrumBins[static_cast<size_t> (i)].load (std::memory_order_relaxed);
    for (int i = 0; i < CashTelemetry::kExtras; ++i)
        t.extra[i] = extras[static_cast<size_t> (i)].load (std::memory_order_relaxed);
    return t;
}

void CashModule::setTelemetryExtra (int index, float value) noexcept
{
    if (index >= 0 && index < CashTelemetry::kExtras)
        extras[static_cast<size_t> (index)].store (value, std::memory_order_relaxed);
}

void CashModule::analyseSpectrum (const juce::AudioBuffer<float>& buffer) noexcept
{
    if (fft == nullptr || fftTime.size() != 1024)
        return;

    const int channels = buffer.getNumChannels();
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            mono += buffer.getSample (ch, i);
        mono /= static_cast<float> (std::max (1, channels));
        fftTime[static_cast<size_t> (fftWrite++)] = mono;
        if (fftWrite < 1024)
            continue;

        fftWrite = 0;
        for (int n = 0; n < 1024; ++n)
        {
            const float w = 0.5f - 0.5f * std::cos (2.0f * dsp::kPi * static_cast<float> (n) / 1023.0f);
            fftWork[static_cast<size_t> (n)] = fftTime[static_cast<size_t> (n)] * w;
        }
        std::fill (fftWork.begin() + 1024, fftWork.end(), 0.0f);
        fft->performFrequencyOnlyForwardTransform (fftWork.data());

        for (int b = 0; b < CashTelemetry::kSpectrumBins; ++b)
        {
            const float t0 = static_cast<float> (b) / static_cast<float> (CashTelemetry::kSpectrumBins);
            const float t1 = static_cast<float> (b + 1) / static_cast<float> (CashTelemetry::kSpectrumBins);
            const float f0 = 20.0f * std::pow (1000.0f, t0);
            const float f1 = 20.0f * std::pow (1000.0f, t1);
            const int i0 = juce::jlimit (1, 511, static_cast<int> (f0 * 1024.0 / sampleRate));
            const int i1 = juce::jlimit (i0, 511, static_cast<int> (f1 * 1024.0 / sampleRate));
            float mag = 0.0f;
            for (int k = i0; k <= i1; ++k)
                mag = std::max (mag, fftWork[static_cast<size_t> (k)]);
            const float db = dsp::gainToDb (mag / 512.0f);
            const float prev = spectrumBins[static_cast<size_t> (b)].load (std::memory_order_relaxed);
            spectrumBins[static_cast<size_t> (b)].store (prev * 0.65f + db * 0.35f, std::memory_order_relaxed);
        }
    }
}

void CashModule::setParameter (std::string_view id, float value)
{
    ensureLayout();
    const int index = indexOfParameter (id);
    if (index < 0)
        return;

    const auto& desc = layout[static_cast<size_t> (index)];
    const float clamped = dsp::clamp (value, desc.minValue, desc.maxValue);
    values[static_cast<size_t> (index)].store (clamped, std::memory_order_relaxed);
    onParameterChanged (index, clamped);
}

float CashModule::getParameter (std::string_view id) const
{
    const int index = indexOfParameter (id);
    return index >= 0 ? values[static_cast<size_t> (index)].load (std::memory_order_relaxed) : 0.0f;
}

int CashModule::indexOfParameter (std::string_view id) const
{
    for (int i = 0; i < static_cast<int> (layout.size()); ++i)
        if (id == layout[static_cast<size_t> (i)].id)
            return i;
    return -1;
}

void CashModule::setBypassed (bool shouldBypass) noexcept
{
    bypassed.store (shouldBypass, std::memory_order_relaxed);
}

MeterReadings CashModule::meters() const noexcept
{
    MeterReadings m;
    m.inputDbL = meterInL.load (std::memory_order_relaxed);
    m.inputDbR = meterInR.load (std::memory_order_relaxed);
    m.outputDbL = meterOutL.load (std::memory_order_relaxed);
    m.outputDbR = meterOutR.load (std::memory_order_relaxed);
    m.gainReductionDb = meterGr.load (std::memory_order_relaxed);
    return m;
}

juce::var CashModule::saveState() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("id", moduleId());
    obj->setProperty ("bypass", bypassed.load());
    auto* params = new juce::DynamicObject();
    for (size_t i = 0; i < layout.size(); ++i)
        params->setProperty (layout[i].id, values[i].load());
    obj->setProperty ("params", juce::var (params));
    return juce::var (obj);
}

void CashModule::loadState (const juce::var& state)
{
    ensureLayout();
    if (auto* obj = state.getDynamicObject())
    {
        setBypassed (static_cast<bool> (obj->getProperty ("bypass")));
        if (auto* params = obj->getProperty ("params").getDynamicObject())
        {
            for (const auto& desc : layout)
            {
                if (params->hasProperty (desc.id))
                    setParameter (desc.id, static_cast<float> (params->getProperty (desc.id)));
            }
        }
    }
}

void CashModule::onParameterChanged (int, float) {}

float CashModule::param (int index) const noexcept
{
    if (index < 0 || index >= static_cast<int> (values.size()))
        return 0.0f;
    return values[static_cast<size_t> (index)].load (std::memory_order_relaxed);
}

float CashModule::param (std::string_view id) const noexcept
{
    return getParameter (id);
}

void CashModule::setGainReductionDb (float gainReductionDb) noexcept
{
    meterGr.store (std::max (0.0f, gainReductionDb), std::memory_order_relaxed);
}

void CashModule::publishMeters (const juce::AudioBuffer<float>& input,
                               const juce::AudioBuffer<float>& output,
                               float gainReductionDb) noexcept
{
    float inL = 0, inR = 0, outL = 0, outR = 0;
    dsp::measurePeaks (input, inL, inR);
    dsp::measurePeaks (output, outL, outR);
    meterInL.store (dsp::gainToDb (inL), std::memory_order_relaxed);
    meterInR.store (dsp::gainToDb (inR), std::memory_order_relaxed);
    meterOutL.store (dsp::gainToDb (outL), std::memory_order_relaxed);
    meterOutR.store (dsp::gainToDb (outR), std::memory_order_relaxed);
    meterGr.store (gainReductionDb, std::memory_order_relaxed);
}

std::unique_ptr<CashModule> createModule (std::string_view moduleId)
{
    if (moduleId == "CashGate")   return std::make_unique<CashGate>();
    if (moduleId == "CashEQ")     return std::make_unique<CashEQ>();
    if (moduleId == "CashDeEss")  return std::make_unique<CashDeEss>();
    if (moduleId == "CashComp")   return std::make_unique<CashComp>();
    if (moduleId == "CashLevel")  return std::make_unique<CashLevel>();
    if (moduleId == "CashSat")    return std::make_unique<CashSat>();
    if (moduleId == "CashFlange") return std::make_unique<CashFlange>();
    if (moduleId == "CashDelay")  return std::make_unique<CashDelay>();
    if (moduleId == "CashVerb")   return std::make_unique<CashVerb>();
    if (moduleId == "CashDouble") return std::make_unique<CashDouble>();
    if (moduleId == "CashBus")    return std::make_unique<CashBus>();
    if (moduleId == "CashLimit")  return std::make_unique<CashLimit>();
    if (moduleId == "CashMaster") return std::make_unique<CashMaster>();
    if (moduleId == "CashTune")   return std::make_unique<CashTune>();
    return nullptr;
}

std::vector<std::string> allModuleIds()
{
    return { "CashTune", "CashGate", "CashEQ", "CashDeEss", "CashComp", "CashLevel", "CashSat",
             "CashFlange", "CashDelay", "CashVerb", "CashDouble", "CashBus", "CashLimit", "CashMaster" };
}

} // namespace cash
