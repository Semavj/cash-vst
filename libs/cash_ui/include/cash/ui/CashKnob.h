#pragma once

#include "cash/ui/CashLookAndFeel.h"

namespace cash
{

class CashKnob final : public juce::Component
{
public:
    explicit CashKnob (const juce::String& name);
    juce::Slider slider;
    void setHardwareStyle (const juce::String& style, const juce::String& cap, juce::Colour ink);
    void resized() override;
    void paint (juce::Graphics& g) override;

private:
    juce::Label label;
    juce::Colour inkColour { 0xffF3F4F6 };
};

} // namespace cash
