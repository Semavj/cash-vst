#pragma once

#include "cash/dsp/DspPrimitives.h"

#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cash
{

enum class ParamType
{
    Float,
    Bool,
    Choice
};

struct ParamDesc
{
    const char* id = "";
    const char* name = "";
    ParamType type = ParamType::Float;
    float minValue = 0.0f;
    float maxValue = 1.0f;
    float defaultValue = 0.0f;
    float step = 0.0f;
    const char* unit = "";
    const char* const* choices = nullptr;
    int choiceCount = 0;
};

struct MeterReadings
{
    float inputDbL = dsp::kMinusInfDb;
    float inputDbR = dsp::kMinusInfDb;
    float outputDbL = dsp::kMinusInfDb;
    float outputDbR = dsp::kMinusInfDb;
    float gainReductionDb = 0.0f;
};

struct CashTelemetry
{
    static constexpr int kSpectrumBins = 64;
    static constexpr int kExtras = 12;
    float spectrum[kSpectrumBins] {};
    float extra[kExtras] {};
};

class CashModule
{
public:
    virtual ~CashModule() = default;

    virtual const char* moduleId() const = 0;
    virtual const char* displayName() const = 0;
    virtual std::vector<ParamDesc> parameterLayout() const = 0;

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void process (juce::AudioBuffer<float>& buffer);

    void setParameter (std::string_view id, float value);
    float getParameter (std::string_view id) const;
    int indexOfParameter (std::string_view id) const;

    void setBypassed (bool shouldBypass) noexcept;
    bool isBypassed() const noexcept { return bypassed.load (std::memory_order_relaxed); }

    void setTempoBpm (double bpm) noexcept { tempoBpm = bpm > 1.0 ? bpm : 120.0; }
    double getTempoBpm() const noexcept { return tempoBpm; }

    MeterReadings meters() const noexcept;
    CashTelemetry telemetry() const noexcept;
    virtual int latencySamples() const { return 0; }

    juce::var saveState() const;
    void loadState (const juce::var& state);

protected:
    virtual void prepareImpl() = 0;
    virtual void resetImpl() = 0;
    virtual void processImpl (juce::AudioBuffer<float>& buffer) = 0;
    virtual void onParameterChanged (int index, float value);

    float param (int index) const noexcept;
    float param (std::string_view id) const noexcept;

    void setGainReductionDb (float gainReductionDb) noexcept;
    void setTelemetryExtra (int index, float value) noexcept;
    juce::AudioBuffer<float>& scratch() noexcept { return scratchBuffer; }
    void publishMeters (const juce::AudioBuffer<float>& input,
                        const juce::AudioBuffer<float>& output,
                        float gainReductionDb) noexcept;

    double sampleRate = 48000.0;
    int maxBlockSize = 512;
    int numChannels = 2;
    double tempoBpm = 132.0;

private:
    void ensureLayout();

    std::vector<ParamDesc> layout;
    std::vector<std::atomic<float>> values;
    std::atomic<bool> bypassed { false };
    std::atomic<float> meterInL { dsp::kMinusInfDb };
    std::atomic<float> meterInR { dsp::kMinusInfDb };
    std::atomic<float> meterOutL { dsp::kMinusInfDb };
    std::atomic<float> meterOutR { dsp::kMinusInfDb };
    std::atomic<float> meterGr { 0.0f };
    dsp::Smoothed bypassMix;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> scratchBuffer;
    bool prepared = false;

    void analyseSpectrum (const juce::AudioBuffer<float>& buffer) noexcept;
    std::array<std::atomic<float>, CashTelemetry::kSpectrumBins> spectrumBins;
    std::array<std::atomic<float>, CashTelemetry::kExtras> extras;
    std::vector<float> fftTime;
    std::vector<float> fftWork;
    int fftWrite = 0;
    std::unique_ptr<juce::dsp::FFT> fft;
};

std::unique_ptr<CashModule> createModule (std::string_view moduleId);
std::vector<std::string> allModuleIds();

} // namespace cash
