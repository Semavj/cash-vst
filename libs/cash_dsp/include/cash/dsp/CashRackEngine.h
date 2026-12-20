#pragma once

#include "cash/dsp/CashModules.h"

#include <memory>
#include <string>
#include <vector>

namespace cash
{

enum class RackPreset
{
    Init = 0,
    CashLead,
    CashAdlibs,
    CashThrows,
    CashMasterBus
};

struct RackMacros
{
    float shine = 0.5f;
    float level = 0.5f;
    float deess = 0.5f;
    float grit = 0.5f;
    float space = 0.5f;
    float width = 0.5f;
    float output = 0.5f;
};

class CashRackEngine
{
public:
    static constexpr int kMaxSlots = 12;

    CashRackEngine();

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void process (juce::AudioBuffer<float>& buffer);

    void setTempoBpm (double bpm);
    void setBypassed (bool shouldBypass) noexcept { bypassed = shouldBypass; }
    bool isBypassed() const noexcept { return bypassed; }

    int getNumSlots() const noexcept { return static_cast<int> (slots.size()); }
    CashModule* getSlot (int index) noexcept;
    const CashModule* getSlot (int index) const noexcept;
    bool addSlot (const std::string& moduleId);
    void removeSlot (int index);
    void moveSlot (int from, int to);
    void setSlotBypass (int index, bool bypass);
    void setSlotSolo (int index, bool solo);
    bool isSlotBypassed (int index) const;
    bool isSlotSolo (int index) const;

    CashBus& parallelBus() noexcept { return *bus; }
    CashDelay& sendDelay() noexcept { return *delay; }
    CashVerb& sendVerb() noexcept { return *verb; }
    CashDouble& sendDouble() noexcept { return *doubler; }

    void setParallelMix (float mix01) noexcept { parallelMix = dsp::clamp (mix01, 0.0f, 1.0f); }
    void setDelaySend (float send01) noexcept { delaySend = dsp::clamp (send01, 0.0f, 1.0f); }
    void setVerbSend (float send01) noexcept { verbSend = dsp::clamp (send01, 0.0f, 1.0f); }
    void setFxWidth (float width01) noexcept { fxWidth = dsp::clamp (width01, 0.0f, 1.0f); }
    float getParallelMix() const noexcept { return parallelMix; }
    float getDelaySend() const noexcept { return delaySend; }
    float getVerbSend() const noexcept { return verbSend; }
    float getFxWidth() const noexcept { return fxWidth; }

    void setMacros (const RackMacros& macros);
    RackMacros getMacros() const noexcept { return macros; }
    void applyMacros();

    void loadPreset (RackPreset preset);
    RackPreset getPreset() const noexcept { return currentPreset; }
    static const char* presetName (RackPreset preset);

    void setInputGainDb (float db) noexcept { inputGainDb = db; }
    void setOutputGainDb (float db) noexcept { outputGainDb = db; }

    MeterReadings meters() const noexcept { return meterState; }
    int latencySamples() const;

    juce::var saveState() const;
    void loadState (const juce::var& state);

private:
    struct Slot
    {
        std::unique_ptr<CashModule> module;
        bool bypass = false;
        bool solo = false;
    };

    void rebuildScratch (int channels, int samples);
    bool anySolo() const;

    std::vector<Slot> slots;
    std::unique_ptr<CashBus> bus;
    std::unique_ptr<CashDelay> delay;
    std::unique_ptr<CashVerb> verb;
    std::unique_ptr<CashDouble> doubler;

    juce::AudioBuffer<float> dry;
    juce::AudioBuffer<float> parallel;
    juce::AudioBuffer<float> send;
    juce::AudioBuffer<float> fx;

    double sampleRate = 48000.0;
    int maxBlockSize = 512;
    int numChannels = 2;
    double tempoBpm = 132.0;
    bool prepared = false;
    bool bypassed = false;

    float parallelMix = 0.0f;
    float delaySend = 0.0f;
    float verbSend = 0.0f;
    float fxWidth = 0.5f;
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
    RackMacros macros;
    RackMacros presetMacros;
    RackPreset currentPreset = RackPreset::Init;
    MeterReadings meterState;
};

} // namespace cash
