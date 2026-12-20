#pragma once

#include "cash/dsp/CashModules.h"
#include "cash/dsp/CashPresets.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace cash
{

class CashStandaloneProcessor final : public juce::AudioProcessor
{
public:
    CashStandaloneProcessor();
    explicit CashStandaloneProcessor (const juce::String& moduleId);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    CashModule& getModule() noexcept { return *module; }

    void storeCompareSlot (bool slotB);
    void recallCompareSlot (bool slotB);
    void toggleBypassFromUi (bool shouldBypass);

    // Declared before apvts so the module exists when the parameter layout is built.
    std::unique_ptr<CashModule> module;
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (CashModule& module);
    void pullParameters();

    juce::ValueTree compareA, compareB;
    bool showingB = false;
};

} // namespace cash

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
