#include "cash/ui/CashLookAndFeel.h"
#include "cash/ui/CashHardware.h"
#include "CashAssets.h"

namespace cash
{

CashLookAndFeel::CashLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff0A0C0F));
    setColour (juce::Label::textColourId, juce::Colour (0xffF3F4F6));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff111418));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff9CA3AF));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffF8FAFC));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1C2128));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffF8FAFC));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3A414C));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2A3038));
    setColour (juce::TextButton::textColourOffId, juce::Colour (0xffF3F4F6));
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xffFDE68A));
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffF8FAFC));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff111418));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff6B7280));
    setColour (juce::ToggleButton::textColourId, juce::Colour (0xffF3F4F6));
    setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffF59E0B));
}

void CashLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (4.0f);
    const auto styleName = slider.getProperties()["cashStyle"].toString();
    const auto capName = slider.getProperties()["cashCap"].toString();
    KnobStyle style = KnobStyle::Bakelite;
    if (styleName == "knurled") style = KnobStyle::Knurled;
    if (styleName == "chicken") style = KnobStyle::ChickenHead;

    KnobCap cap = KnobCap::Gunmetal;
    if (capName == "silver") cap = KnobCap::Silver;
    else if (capName == "black") cap = KnobCap::Black;
    else if (capName == "red") cap = KnobCap::Red;
    else if (capName == "blue") cap = KnobCap::Blue;
    else if (capName == "gold") cap = KnobCap::Gold;
    else if (capName == "cream") cap = KnobCap::Cream;

    const auto pointer = slider.findColour (juce::Slider::thumbColourId, true);
    CashHardware::paintKnob (g, bounds, sliderPos, startAngle, endAngle, style, cap,
                             pointer.isTransparent() ? juce::Colour (0xffF8FAFC) : pointer);
}

void CashLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = down || button.getToggleState();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.2f), 3.0f);

    juce::ColourGradient face (on ? juce::Colour (0xffFDE68A) : juce::Colour (0xffF3F4F6),
                               bounds.getX(), bounds.getY(),
                               on ? juce::Colour (0xffB45309) : juce::Colour (0xff4B5563),
                               bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (face);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (highlighted ? juce::Colour (0xffFDE68A) : juce::Colour (0xff1F2937));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawLine (bounds.getX() + 3.0f, bounds.getY() + 2.0f, bounds.getRight() - 3.0f, bounds.getY() + 2.0f, 1.0f);
    if (on)
    {
        g.setColour (juce::Colour (0xffF59E0B).withAlpha (0.28f));
        g.fillRoundedRectangle (bounds.expanded (2.0f), 4.0f);
    }
}

void CashLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.0f), 3.0f);
    juce::ColourGradient glass (juce::Colour (0xff1F2933), bounds.getX(), bounds.getY(),
                                juce::Colour (0xff0B1220), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (juce::Colour (0xffD1D5DB));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
    juce::Path arrow;
    const float cx = bounds.getRight() - 12.0f;
    const float cy = bounds.getCentreY();
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (juce::Colour (0xffF6C453));
    g.fillPath (arrow);
}

void CashLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float, float, juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const bool vertical = style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical;
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height));
    const auto palette = paletteForModule (slider.getProperties()["cashModule"].toString());
    CashHardware::paintFader (g, bounds, sliderPos, vertical, palette);
}

juce::Font CashLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (11.0f, juce::Font::bold));
}

juce::Font CashLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.0f, juce::Font::bold));
}

juce::Font CashLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (11.0f, juce::Font::bold));
}

void CashLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (button.getToggleState() ? juce::Colour (0xff1C1917) : juce::Colour (0xff111827));
    g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

juce::Image loadCashRackLogo()
{
    return juce::ImageCache::getFromMemory (CashAssets::cashracklogo_jpg, CashAssets::cashracklogo_jpgSize);
}

} // namespace cash
