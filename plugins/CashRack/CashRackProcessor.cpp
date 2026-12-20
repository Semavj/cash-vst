#include "CashRackProcessor.h"
#include "CashRackEditor.h"

CashRackProcessor::CashRackProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    engine.loadPreset (cash::RackPreset::CashLead);
}

void CashRackProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples (engine.latencySamples());
}

void CashRackProcessor::releaseResources()
{
    engine.reset();
}

bool CashRackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && out == layouts.getMainInputChannelSet();
}

void CashRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (pos->getBpm())
                engine.setTempoBpm (*pos->getBpm());
    engine.process (buffer);
}

juce::AudioProcessorEditor* CashRackProcessor::createEditor()
{
    return new CashRackEditor (*this);
}

void CashRackProcessor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, 4, index);
    engine.loadPreset (static_cast<cash::RackPreset> (currentProgram));
}

const juce::String CashRackProcessor::getProgramName (int index)
{
    return cash::CashRackEngine::presetName (static_cast<cash::RackPreset> (index));
}

void CashRackProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto json = juce::JSON::toString (engine.saveState());
    destData.replaceAll (json.toRawUTF8(), json.getNumBytesAsUTF8());
}

void CashRackProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto json = juce::String::fromUTF8 (static_cast<const char*> (data), sizeInBytes);
    engine.loadState (juce::JSON::parse (json));
}

#if ! defined(CASH_UI_SNAPSHOT)
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CashRackProcessor();
}
#endif
