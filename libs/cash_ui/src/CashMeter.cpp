#include "cash/ui/CashMeter.h"
#include "cash/ui/CashHardware.h"

namespace cash
{

CashMeter::CashMeter()
{
    startTimerHz (30);
}

void CashMeter::setLevels (float leftDb, float rightDb, float gainReductionDb)
{
    left = leftDb;
    right = rightDb;
    gr = gainReductionDb;
}

void CashMeter::timerCallback()
{
    shownL += (left - shownL) * 0.35f;
    shownR += (right - shownR) * 0.35f;
    repaint();
}

void CashMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto leftCol = bounds.removeFromLeft (bounds.getWidth() * 0.48f);
    CashHardware::paintLedLadder (g, leftCol, (shownL + 60.0f) / 60.0f, true);
    CashHardware::paintLedLadder (g, bounds, (shownR + 60.0f) / 60.0f, true);
    juce::ignoreUnused (gr);
}

} // namespace cash
