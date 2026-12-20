#include "CashStandaloneProcessor.h"
#include "CashStandaloneEditor.h"

namespace cash
{

static std::unique_ptr<CashModule> makeStandaloneModule()
{
#if defined(CASH_STANDALONE_MODULE)
    #define CASH_STRINGIFY_INNER(x) #x
    #define CASH_STRINGIFY(x) CASH_STRINGIFY_INNER(x)
    return createModule (CASH_STRINGIFY (CASH_STANDALONE_MODULE));
#else
    return createModule ("CashEQ");
#endif
}

juce::AudioProcessorValueTreeState::ParameterLayout CashStandaloneProcessor::createLayout (CashModule& module)
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    if (module.moduleId() == nullptr)
        return {};

    for (const auto& desc : module.parameterLayout())
    {
        if (desc.type == ParamType::Bool)
        {
            params.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { desc.id, 1 }, desc.name, desc.defaultValue >= 0.5f));
        }
        else if (desc.type == ParamType::Choice)
        {
            juce::StringArray choices;
            for (int i = 0; i < desc.choiceCount; ++i)
                choices.add (desc.choices[i]);
            params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { desc.id, 1 }, desc.name, choices, static_cast<int> (desc.defaultValue)));
        }
        else
        {
            juce::NormalisableRange<float> range (desc.minValue, desc.maxValue, desc.step > 0.0f ? desc.step : 0.0f);
            params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { desc.id, 1 }, desc.name, range, desc.defaultValue));
        }
    }
    params.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return { params.begin(), params.end() };
}

CashStandaloneProcessor::CashStandaloneProcessor()
    : CashStandaloneProcessor (makeStandaloneModule()->moduleId())
{
}

CashStandaloneProcessor::CashStandaloneProcessor (const juce::String& moduleId)
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      module (createModule (moduleId.toStdString())),
      apvts (*this, nullptr, "PARAMS", createLayout (*module))
{
    applyModuleDefaults (*module);
}

void CashStandaloneProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    module->prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples (module->latencySamples());
}

void CashStandaloneProcessor::releaseResources()
{
    module->reset();
}

bool CashStandaloneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && out == layouts.getMainInputChannelSet();
}

void CashStandaloneProcessor::pullParameters()
{
    for (const auto& desc : module->parameterLayout())
        if (auto* p = apvts.getRawParameterValue (desc.id))
            module->setParameter (desc.id, p->load());
    if (auto* bpm = getPlayHead())
        if (auto pos = bpm->getPosition())
            if (pos->getBpm())
                module->setTempoBpm (*pos->getBpm());
}

void CashStandaloneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    pullParameters();
    const bool bypass = apvts.getRawParameterValue ("bypass")->load() >= 0.5f;
    module->setBypassed (bypass);
    module->process (buffer);
}

juce::AudioProcessorEditor* CashStandaloneProcessor::createEditor()
{
    return new CashStandaloneEditor (*this);
}

const juce::String CashStandaloneProcessor::getName() const
{
    return module->displayName();
}

void CashStandaloneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void CashStandaloneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

void CashStandaloneProcessor::storeCompareSlot (bool slotB)
{
    (slotB ? compareB : compareA) = apvts.copyState();
}

void CashStandaloneProcessor::recallCompareSlot (bool slotB)
{
    auto& slot = slotB ? compareB : compareA;
    if (slot.isValid())
        apvts.replaceState (slot.createCopy());
    showingB = slotB;
}

void CashStandaloneProcessor::toggleBypassFromUi (bool shouldBypass)
{
    if (auto* p = apvts.getParameter ("bypass"))
        p->setValueNotifyingHost (shouldBypass ? 1.0f : 0.0f);
}

} // namespace cash

#if ! defined(CASH_UI_SNAPSHOT)
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new cash::CashStandaloneProcessor();
}
#endif
