#include "cash/dsp/CashPresets.h"

namespace cash
{

static void set (CashModule& m, const char* id, float v)
{
    m.setParameter (id, v);
}

void applyModuleDefaults (CashModule& module)
{
    const auto layout = module.parameterLayout();
    for (const auto& p : layout)
        module.setParameter (p.id, p.defaultValue);
}

static void configureLeadEq (CashEQ& eq)
{
    set (eq, "mode", 0.0f);
    set (eq, "hpfFreq", 72.0f);
    set (eq, "hpfSlope", 0.0f);
    set (eq, "lpfFreq", 20000.0f);
    set (eq, "airFreq", 10000.0f);
    set (eq, "airGain", 2.0f);
    set (eq, "b1Freq", 80.0f);   set (eq, "b1Gain", 0.0f);  set (eq, "b1Type", 1.0f);
    set (eq, "b2Freq", 150.0f);  set (eq, "b2Gain", 4.8f);  set (eq, "b2Q", 0.75f); set (eq, "b2Type", 0.0f);
    set (eq, "b3Freq", 550.0f);  set (eq, "b3Gain", -3.1f); set (eq, "b3Q", 1.15f); set (eq, "b3Type", 0.0f);
    set (eq, "b4Freq", 1800.0f); set (eq, "b4Gain", 0.6f);  set (eq, "b4Q", 0.8f);  set (eq, "b4Type", 0.0f);
    set (eq, "b5Freq", 3200.0f); set (eq, "b5Gain", 3.4f);  set (eq, "b5Q", 0.7f);  set (eq, "b5Type", 2.0f);
    set (eq, "b6Freq", 8000.0f); set (eq, "b6Gain", 1.4f);  set (eq, "b6Q", 0.7f);  set (eq, "b6Type", 2.0f);
    set (eq, "b7Freq", 12000.0f);set (eq, "b7Gain", 0.6f);  set (eq, "b7Type", 2.0f);
}

void applyFactoryPreset (CashRackEngine& engine, RackPreset preset)
{
    while (engine.getNumSlots() > 0)
        engine.removeSlot (0);

    engine.setParallelMix (0.0f);
    engine.setDelaySend (0.0f);
    engine.setVerbSend (0.0f);
    engine.setFxWidth (0.35f);
    engine.setInputGainDb (0.0f);
    engine.setOutputGainDb (0.0f);

    auto add = [&] (const char* id) -> CashModule*
    {
        engine.addSlot (id);
        return engine.getSlot (engine.getNumSlots() - 1);
    };

    if (preset == RackPreset::Init)
    {
        add ("CashEQ");
        add ("CashComp");
        return;
    }

    if (preset == RackPreset::CashLead)
    {
        if (auto* tune = add ("CashTune"))
        {
            set (*tune, "key", 0.0f);
            set (*tune, "scale", 1.0f);
            set (*tune, "retune", 0.62f);
            set (*tune, "humanize", 0.22f);
            set (*tune, "amount", 0.85f);
        }
        if (auto* gate = add ("CashGate"))
        {
            set (*gate, "threshold", -56.0f);
            set (*gate, "reduction", 14.0f);
        }
        if (auto* deess = add ("CashDeEss"))
        {
            set (*deess, "freq", 4800.0f);
            set (*deess, "threshold", -26.0f);
            set (*deess, "range", 6.0f);
            set (*deess, "mode", 0.0f);
        }
        if (auto* eq = dynamic_cast<CashEQ*> (add ("CashEQ")))
            configureLeadEq (*eq);
        if (auto* opto = add ("CashComp"))
        {
            set (*opto, "mode", 0.0f);
            set (*opto, "threshold", -20.0f);
            set (*opto, "ratio", 3.0f);
            set (*opto, "attack", 14.0f);
            set (*opto, "release", 220.0f);
            set (*opto, "makeup", 2.5f);
        }
        if (auto* vca = add ("CashComp"))
        {
            set (*vca, "mode", 2.0f);
            set (*vca, "threshold", -16.0f);
            set (*vca, "ratio", 2.4f);
            set (*vca, "attack", 8.0f);
            set (*vca, "release", 120.0f);
            set (*vca, "makeup", 1.5f);
        }
        if (auto* level = add ("CashLevel"))
        {
            set (*level, "amount", 0.78f);
            set (*level, "gate", -58.0f);
            set (*level, "output", -1.0f);
        }
        if (auto* sat = add ("CashSat"))
        {
            set (*sat, "drive", 0.18f);
            set (*sat, "character", 0.0f);
            set (*sat, "mix", 0.18f);
            set (*sat, "tone", 0.15f);
        }
        if (auto* limit = add ("CashLimit"))
            set (*limit, "ceiling", -0.1f);

        engine.parallelBus().setParameter ("threshold", -18.0f);
        engine.parallelBus().setParameter ("blend", 0.7f);
        engine.parallelBus().setParameter ("mix", 1.0f);
        engine.parallelBus().setParameter ("makeup", 6.0f);
        engine.setParallelMix (0.10f);

        engine.sendDelay().setParameter ("note", 1.0f);
        engine.sendDelay().setParameter ("feedback", 0.18f);
        engine.sendDelay().setParameter ("mix", 1.0f);
        engine.sendVerb().setParameter ("mode", 1.0f);
        engine.sendVerb().setParameter ("decay", 2.4f);
        engine.sendVerb().setParameter ("predelay", 22.0f);
        engine.sendVerb().setParameter ("mix", 1.0f);
        engine.sendVerb().setParameter ("width", 0.9f);
        engine.setDelaySend (0.03f);
        engine.setVerbSend (0.07f);
        engine.setFxWidth (0.55f);
        return;
    }

    if (preset == RackPreset::CashAdlibs)
    {
        if (auto* tune = add ("CashTune"))
        {
            set (*tune, "retune", 0.7f);
            set (*tune, "amount", 0.9f);
        }
        if (auto* eq = add ("CashEQ"))
        {
            set (*eq, "mode", 1.0f);
            set (*eq, "telHpf", 340.0f);
            set (*eq, "telLpf", 4500.0f);
        }
        if (auto* comp = add ("CashComp"))
        {
            set (*comp, "mode", 0.0f);
            set (*comp, "threshold", -22.0f);
            set (*comp, "ratio", 3.2f);
            set (*comp, "makeup", 3.0f);
        }
        if (auto* dbl = add ("CashDouble"))
        {
            set (*dbl, "width", 1.7f);
            set (*dbl, "mix", 0.55f);
            set (*dbl, "detune", 12.0f);
            set (*dbl, "panRate", 0.15f);
            set (*dbl, "panDepth", 0.25f);
        }
        if (auto* verb = add ("CashVerb"))
        {
            set (*verb, "mode", 0.0f);
            set (*verb, "decay", 6.4f);
            set (*verb, "predelay", 28.0f);
            set (*verb, "mix", 0.42f);
            set (*verb, "width", 1.0f);
            set (*verb, "hpf", 220.0f);
            set (*verb, "damping", 0.35f);
        }
        if (auto* limit = add ("CashLimit"))
            set (*limit, "ceiling", -0.1f);

        engine.setVerbSend (0.0f);
        engine.setDelaySend (0.0f);
        return;
    }

    if (preset == RackPreset::CashThrows)
    {
        add ("CashTune");
        if (auto* delay = add ("CashDelay"))
        {
            set (*delay, "note", 1.0f);
            set (*delay, "feedback", 0.38f);
            set (*delay, "mix", 0.45f);
            set (*delay, "pingpong", 1.0f);
            set (*delay, "hpf", 180.0f);
            set (*delay, "lpf", 6500.0f);
        }
        if (auto* flange = add ("CashFlange"))
        {
            set (*flange, "rate", 0.22f);
            set (*flange, "depth", 0.55f);
            set (*flange, "mix", 0.4f);
            set (*flange, "feedback", 0.3f);
        }
        if (auto* eq = add ("CashEQ"))
        {
            set (*eq, "hpfFreq", 156.0f);
            set (*eq, "b5Freq", 3900.0f);
            set (*eq, "b5Gain", 2.6f);
            set (*eq, "b6Freq", 7900.0f);
            set (*eq, "b6Gain", -2.3f);
            set (*eq, "b6Type", 2.0f);
        }
        if (auto* verb = add ("CashVerb"))
        {
            set (*verb, "mode", 1.0f);
            set (*verb, "decay", 2.8f);
            set (*verb, "mix", 0.28f);
        }
        if (auto* dbl = add ("CashDouble"))
        {
            set (*dbl, "width", 1.5f);
            set (*dbl, "mix", 0.4f);
        }
        engine.sendDelay().setParameter ("note", 2.0f);
        engine.sendVerb().setParameter ("decay", 3.2f);
        engine.setDelaySend (0.18f);
        engine.setVerbSend (0.16f);
        engine.setFxWidth (0.8f);
        return;
    }

    if (preset == RackPreset::CashMasterBus)
    {
        if (auto* master = add ("CashMaster"))
        {
            set (*master, "weight", 1.4f);
            set (*master, "mid", 0.9f);
            set (*master, "glue", 0.4f);
            set (*master, "sheen", 0.22f);
            set (*master, "width", 1.05f);
            set (*master, "ceiling", -0.1f);
        }
        if (auto* limit = add ("CashLimit"))
            set (*limit, "ceiling", -0.1f);
    }
}

} // namespace cash
