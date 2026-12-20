#pragma once

#include "cash/dsp/CashRackEngine.h"
#include "cash/ui/CashHeaderBar.h"
#include "cash/ui/CashKnob.h"
#include "cash/ui/CashModulePanel.h"

#include <functional>

namespace cash
{

class CashRackPanel final : public juce::Component, private juce::Timer
{
public:
    explicit CashRackPanel (CashRackEngine& engine);
    ~CashRackPanel() override;

    CashHeaderBar header;
    std::function<void()> onStateChanged;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void refresh();

private:
    class SlotList;

    void timerCallback() override;
    void rebuildMacros();
    void selectSlot (int index);

    CashRackEngine& engine;
    std::unique_ptr<SlotList> slotList;
    CashModulePanel modulePanel;
    juce::ComboBox addBox;
    juce::TextButton addButton { "ADD" };
    juce::TextButton removeButton { "REMOVE" };
    juce::TextButton bypassButton { "SLOT BYP" };
    juce::TextButton soloButton { "SOLO" };
    CashKnob shine { "Shine" };
    CashKnob level { "Level" };
    CashKnob deess { "De-Ess" };
    CashKnob grit { "Grit" };
    CashKnob space { "Space" };
    CashKnob width { "Width" };
    CashKnob output { "Output" };
    CashKnob parallel { "Parallel" };
    CashKnob delaySend { "Delay Send" };
    CashKnob verbSend { "Verb Send" };
    CashKnob fxWidth { "FX Width" };
    int selectedSlot = 0;
};

} // namespace cash
