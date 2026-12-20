#include "cash/ui/CashHeaderBar.h"
#include "cash/ui/CashHardware.h"

namespace cash
{

CashHeaderBar::CashHeaderBar()
{
    logo = loadCashRackLogo();
    addAndMakeVisible (presetBox);
    addAndMakeVisible (bypassButton);
    addAndMakeVisible (compareButton);
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);
    bypassButton.setClickingTogglesState (true);
    compareButton.setClickingTogglesState (true);
}

void CashHeaderBar::setTitle (const juce::String& title)
{
    productTitle = title;
    repaint();
}

void CashHeaderBar::paint (juce::Graphics& g)
{
    const auto palette = rackPalette();
    CashHardware::paintFaceplate (g, getLocalBounds(), palette, {}, juce::String::fromUTF8 ("CASH AUDIO  ·  CR"), true);

    auto logoArea = juce::Rectangle<int> (40, 8, 58, 58);
    if (logo.isValid())
        g.drawImage (logo, logoArea.toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);

    g.setColour (palette.ink);
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText (productTitle, 104, 10, 220, 26, juce::Justification::centredLeft);
    g.setColour (palette.inkMuted);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("19-INCH STUDIO RACK", 104, 34, 220, 16, juce::Justification::centredLeft);

    CashHardware::paintJewel (g, { 332.0f, 24.0f }, 5.5f, juce::Colour (0xff22C55E), true);
    CashHardware::paintJewel (g, { 350.0f, 24.0f }, 5.5f, juce::Colour (0xffF59E0B), ! bypassButton.getToggleState());
}

void CashHeaderBar::resized()
{
    auto r = getLocalBounds().reduced (34, 10);
    r.removeFromLeft (330);
    outputMeter.setBounds (r.removeFromRight (42).reduced (1, 2));
    inputMeter.setBounds (r.removeFromRight (42).reduced (1, 2));
    compareButton.setBounds (r.removeFromRight (52).reduced (3, 10));
    bypassButton.setBounds (r.removeFromRight (78).reduced (3, 10));
    presetBox.setBounds (r.removeFromRight (168).reduced (4, 12));
}

} // namespace cash
