#pragma once

#include "CashStandaloneProcessor.h"
#include "cash/ui/CashHeaderBar.h"
#include "cash/ui/CashLookAndFeel.h"
#include "cash/ui/CashModulePanel.h"

namespace cash
{

class CashStandaloneEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CashStandaloneEditor (CashStandaloneProcessor&);
    ~CashStandaloneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    CashStandaloneProcessor& processor;
    CashLookAndFeel lookAndFeel;
    CashHeaderBar header;
    CashModulePanel panel;
    bool showingB = false;
};

} // namespace cash
