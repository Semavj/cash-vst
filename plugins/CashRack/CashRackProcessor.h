#pragma once

#include "cash/dsp/CashRackEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

class CashRackProcessor final : public juce::AudioProcessor
{
public:
    CashRackProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Cash Rack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    cash::CashRackEngine& getEngine() noexcept { return engine; }

private:
    cash::CashRackEngine engine;
    int currentProgram = 1;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
