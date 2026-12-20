#pragma once

#include "CashRackProcessor.h"
#include "cash/ui/CashLookAndFeel.h"
#include "cash/ui/CashRackPanel.h"

class CashRackEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CashRackEditor (CashRackProcessor&);
    ~CashRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    CashRackProcessor& processor;
    cash::CashLookAndFeel lookAndFeel;
    cash::CashRackPanel panel;
};
