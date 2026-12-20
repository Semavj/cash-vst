#pragma once

#include "cash/ui/CashLookAndFeel.h"

namespace cash
{

class CashMeter final : public juce::Component, private juce::Timer
{
public:
    CashMeter();
    void setLevels (float leftDb, float rightDb, float gainReductionDb = 0.0f);
    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override;
    float left = -100.0f;
    float right = -100.0f;
    float gr = 0.0f;
    float shownL = -100.0f;
    float shownR = -100.0f;
};

} // namespace cash
