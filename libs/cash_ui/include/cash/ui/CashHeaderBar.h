#pragma once

#include "cash/ui/CashLookAndFeel.h"
#include "cash/ui/CashMeter.h"

namespace cash
{

class CashHeaderBar final : public juce::Component
{
public:
    CashHeaderBar();

    juce::ComboBox presetBox;
    juce::TextButton bypassButton { "BYPASS" };
    juce::TextButton compareButton { "A/B" };
    CashMeter inputMeter;
    CashMeter outputMeter;

    void setTitle (const juce::String& title);
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    juce::Image logo;
    juce::String productTitle { "Cash Rack" };
};

} // namespace cash
