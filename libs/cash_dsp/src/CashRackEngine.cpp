#include "cash/dsp/CashPresets.h"

namespace cash
{

CashRackEngine::CashRackEngine()
{
    bus = std::make_unique<CashBus>();
    delay = std::make_unique<CashDelay>();
    verb = std::make_unique<CashVerb>();
    doubler = std::make_unique<CashDouble>();
    loadPreset (RackPreset::CashLead);
}

void CashRackEngine::prepare (double newSampleRate, int newMaxBlock, int newChannels)
{
    sampleRate = newSampleRate;
    maxBlockSize = std::max (16, newMaxBlock);
    numChannels = std::max (1, newChannels);
    prepared = true;

    auto prep = [&] (CashModule& m)
    {
        m.setTempoBpm (tempoBpm);
        m.prepare (sampleRate, maxBlockSize, numChannels);
    };

    for (auto& slot : slots)
        prep (*slot.module);
    prep (*bus);
    prep (*delay);
    prep (*verb);
    prep (*doubler);
    rebuildScratch (numChannels, maxBlockSize);
}

void CashRackEngine::reset()
{
    for (auto& slot : slots)
        slot.module->reset();
    bus->reset();
    delay->reset();
    verb->reset();
    doubler->reset();
}

void CashRackEngine::rebuildScratch (int channels, int samples)
{
    dry.setSize (channels, samples, false, false, true);
    parallel.setSize (channels, samples, false, false, true);
    send.setSize (channels, samples, false, false, true);
    fx.setSize (channels, samples, false, false, true);
}

void CashRackEngine::setTempoBpm (double bpm)
{
    tempoBpm = bpm > 1.0 ? bpm : 120.0;
    for (auto& slot : slots)
        slot.module->setTempoBpm (tempoBpm);
    bus->setTempoBpm (tempoBpm);
    delay->setTempoBpm (tempoBpm);
    verb->setTempoBpm (tempoBpm);
    doubler->setTempoBpm (tempoBpm);
}

CashModule* CashRackEngine::getSlot (int index) noexcept
{
    if (index < 0 || index >= getNumSlots())
        return nullptr;
    return slots[static_cast<size_t> (index)].module.get();
}

const CashModule* CashRackEngine::getSlot (int index) const noexcept
{
    if (index < 0 || index >= getNumSlots())
        return nullptr;
    return slots[static_cast<size_t> (index)].module.get();
}

bool CashRackEngine::addSlot (const std::string& moduleId)
{
    if (getNumSlots() >= kMaxSlots)
        return false;
    auto module = createModule (moduleId);
    if (module == nullptr)
        return false;
    applyModuleDefaults (*module);
    if (prepared)
    {
        module->setTempoBpm (tempoBpm);
        module->prepare (sampleRate, maxBlockSize, numChannels);
    }
    slots.push_back ({ std::move (module), false, false });
    return true;
}

void CashRackEngine::removeSlot (int index)
{
    if (index < 0 || index >= getNumSlots())
        return;
    slots.erase (slots.begin() + index);
}

void CashRackEngine::moveSlot (int from, int to)
{
    if (from < 0 || to < 0 || from >= getNumSlots() || to >= getNumSlots() || from == to)
        return;
    auto slot = std::move (slots[static_cast<size_t> (from)]);
    slots.erase (slots.begin() + from);
    slots.insert (slots.begin() + to, std::move (slot));
}

void CashRackEngine::setSlotBypass (int index, bool bypass)
{
    if (auto* slot = (index >= 0 && index < getNumSlots() ? &slots[static_cast<size_t> (index)] : nullptr))
    {
        slot->bypass = bypass;
        slot->module->setBypassed (bypass);
    }
}

void CashRackEngine::setSlotSolo (int index, bool solo)
{
    if (index >= 0 && index < getNumSlots())
        slots[static_cast<size_t> (index)].solo = solo;
}

bool CashRackEngine::isSlotBypassed (int index) const
{
    return index >= 0 && index < getNumSlots() && slots[static_cast<size_t> (index)].bypass;
}

bool CashRackEngine::isSlotSolo (int index) const
{
    return index >= 0 && index < getNumSlots() && slots[static_cast<size_t> (index)].solo;
}

bool CashRackEngine::anySolo() const
{
    for (const auto& slot : slots)
        if (slot.solo)
            return true;
    return false;
}

void CashRackEngine::setMacros (const RackMacros& newMacros)
{
    macros = newMacros;
    applyMacros();
}

void CashRackEngine::applyMacros()
{
    auto setIf = [] (CashModule* m, const char* id, float v)
    {
        if (m != nullptr && m->indexOfParameter (id) >= 0)
            m->setParameter (id, v);
    };

    for (auto& slot : slots)
    {
        auto* m = slot.module.get();
        const auto id = std::string (m->moduleId());
        if (id == "CashEQ")
        {
            const float air = (macros.shine - 0.5f) * 8.0f;
            setIf (m, "airGain", m->getParameter ("airGain") + 0.0f); // keep preset, then offset below
            setIf (m, "airGain", dsp::clamp (/* baseline restored by preset; macros are absolute offsets from 0.5 */
                                             (macros.shine - 0.5f) * 10.0f + 2.0f, -12.0f, 12.0f));
            juce::ignoreUnused (air);
        }
        if (id == "CashSat")
        {
            setIf (m, "drive", dsp::clamp (macros.grit, 0.0f, 1.0f));
            setIf (m, "mix", dsp::clamp (0.1f + macros.grit * 0.4f + macros.shine * 0.15f, 0.0f, 1.0f));
        }
        if (id == "CashLevel")
            setIf (m, "amount", macros.level);
        if (id == "CashDeEss")
            setIf (m, "range", macros.deess * 12.0f);
        if (id == "CashDouble")
            setIf (m, "width", 0.4f + macros.width * 1.4f);
    }

    delaySend = macros.space * 0.35f;
    verbSend = macros.space * 0.45f;
    setIf (doubler.get(), "width", 0.5f + macros.width * 1.3f);
    outputGainDb = (macros.output - 0.5f) * 12.0f;
}

void CashRackEngine::loadPreset (RackPreset preset)
{
    currentPreset = preset;
    applyFactoryPreset (*this, preset);
}

const char* CashRackEngine::presetName (RackPreset preset)
{
    switch (preset)
    {
        case RackPreset::CashLead: return "Cash Lead";
        case RackPreset::CashAdlibs: return "Cash Adlibs";
        case RackPreset::CashThrows: return "Cash Throws";
        case RackPreset::CashMasterBus: return "Cash Master Bus";
        default: return "Init";
    }
}

int CashRackEngine::latencySamples() const
{
    int latency = 0;
    for (const auto& slot : slots)
        if (! slot.bypass)
            latency += slot.module->latencySamples();
    latency = std::max (latency, delay->latencySamples());
    latency = std::max (latency, verb->latencySamples());
    return latency;
}

void CashRackEngine::process (juce::AudioBuffer<float>& buffer)
{
    if (! prepared)
        prepare (sampleRate, buffer.getNumSamples(), buffer.getNumChannels());

    const int samples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    if (samples > dry.getNumSamples() || channels > dry.getNumChannels())
        rebuildScratch (channels, samples);

    dry.makeCopyOf (buffer, true);
    const float inGain = dsp::dbToGain (inputGainDb);
    buffer.applyGain (inGain);

    float inL = 0, inR = 0;
    dsp::measurePeaks (buffer, inL, inR);

    if (! bypassed)
    {
        const bool solo = anySolo();
        for (auto& slot : slots)
        {
            const bool skip = slot.bypass || (solo && ! slot.solo);
            slot.module->setBypassed (skip);
            slot.module->process (buffer);
        }

        if (parallelMix > 0.0001f)
        {
            parallel.makeCopyOf (buffer, true);
            bus->process (parallel);
            for (int ch = 0; ch < channels; ++ch)
            {
                auto* out = buffer.getWritePointer (ch);
                const auto* par = parallel.getReadPointer (ch);
                for (int i = 0; i < samples; ++i)
                    out[i] += par[i] * parallelMix;
            }
        }

        if (delaySend > 0.0001f || verbSend > 0.0001f)
        {
            send.makeCopyOf (buffer, true);
            fx.clear();
            if (delaySend > 0.0001f)
            {
                parallel.makeCopyOf (send, true);
                delay->setParameter ("mix", 1.0f);
                delay->process (parallel);
                for (int ch = 0; ch < channels; ++ch)
                    fx.addFrom (ch, 0, parallel, ch, 0, samples, delaySend);
            }
            if (verbSend > 0.0001f)
            {
                parallel.makeCopyOf (send, true);
                verb->setParameter ("mix", 1.0f);
                verb->process (parallel);
                for (int ch = 0; ch < channels; ++ch)
                    fx.addFrom (ch, 0, parallel, ch, 0, samples, verbSend);
            }
            doubler->setParameter ("mix", fxWidth);
            doubler->process (fx);
            for (int ch = 0; ch < channels; ++ch)
                buffer.addFrom (ch, 0, fx, ch, 0, samples);
        }
    }

    buffer.applyGain (dsp::dbToGain (outputGainDb));

    for (int ch = 0; ch < channels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        for (int i = 0; i < samples; ++i)
            out[i] = dsp::sanitize (out[i]);
    }

    float outL = 0, outR = 0;
    dsp::measurePeaks (buffer, outL, outR);
    meterState.inputDbL = dsp::gainToDb (inL);
    meterState.inputDbR = dsp::gainToDb (inR);
    meterState.outputDbL = dsp::gainToDb (outL);
    meterState.outputDbR = dsp::gainToDb (outR);
    meterState.gainReductionDb = 0.0f;
    for (const auto& slot : slots)
        meterState.gainReductionDb = std::max (meterState.gainReductionDb, slot.module->meters().gainReductionDb);
}

juce::var CashRackEngine::saveState() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("preset", static_cast<int> (currentPreset));
    obj->setProperty ("parallelMix", parallelMix);
    obj->setProperty ("delaySend", delaySend);
    obj->setProperty ("verbSend", verbSend);
    obj->setProperty ("fxWidth", fxWidth);
    obj->setProperty ("inputGainDb", inputGainDb);
    obj->setProperty ("outputGainDb", outputGainDb);
    juce::Array<juce::var> slotVars;
    for (const auto& slot : slots)
    {
        auto* s = new juce::DynamicObject();
        s->setProperty ("bypass", slot.bypass);
        s->setProperty ("solo", slot.solo);
        s->setProperty ("module", slot.module->saveState());
        slotVars.add (juce::var (s));
    }
    obj->setProperty ("slots", slotVars);
    obj->setProperty ("bus", bus->saveState());
    obj->setProperty ("delay", delay->saveState());
    obj->setProperty ("verb", verb->saveState());
    obj->setProperty ("double", doubler->saveState());
    return juce::var (obj);
}

void CashRackEngine::loadState (const juce::var& state)
{
    auto* obj = state.getDynamicObject();
    if (obj == nullptr)
        return;

    currentPreset = static_cast<RackPreset> (static_cast<int> (obj->getProperty ("preset")));
    parallelMix = static_cast<float> (obj->getProperty ("parallelMix"));
    delaySend = static_cast<float> (obj->getProperty ("delaySend"));
    verbSend = static_cast<float> (obj->getProperty ("verbSend"));
    fxWidth = static_cast<float> (obj->getProperty ("fxWidth"));
    inputGainDb = static_cast<float> (obj->getProperty ("inputGainDb"));
    outputGainDb = static_cast<float> (obj->getProperty ("outputGainDb"));

    slots.clear();
    if (auto* arr = obj->getProperty ("slots").getArray())
    {
        for (const auto& item : *arr)
        {
            if (auto* s = item.getDynamicObject())
            {
                auto moduleState = s->getProperty ("module");
                const auto id = moduleState.getProperty ("id", {}).toString().toStdString();
                if (addSlot (id))
                {
                    slots.back().module->loadState (moduleState);
                    setSlotBypass (getNumSlots() - 1, static_cast<bool> (s->getProperty ("bypass")));
                    setSlotSolo (getNumSlots() - 1, static_cast<bool> (s->getProperty ("solo")));
                }
            }
        }
    }
    bus->loadState (obj->getProperty ("bus"));
    delay->loadState (obj->getProperty ("delay"));
    verb->loadState (obj->getProperty ("verb"));
    doubler->loadState (obj->getProperty ("double"));
}

} // namespace cash
