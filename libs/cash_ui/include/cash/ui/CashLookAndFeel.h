#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cash
{

struct CashColours
{
    static constexpr juce::uint32 background = 0xff0B0C0E;
    static constexpr juce::uint32 panel = 0xff16181D;
    static constexpr juce::uint32 rail = 0xff2A2E37;
    static constexpr juce::uint32 text = 0xffE8EAED;
    static constexpr juce::uint32 muted = 0xff9AA0A8;
    static constexpr juce::uint32 titanium = 0xff8A9099;
    static constexpr juce::uint32 emerald = 0xff22C55E;
    static constexpr juce::uint32 emeraldBright = 0xff4ADE80;
    static constexpr juce::uint32 amber = 0xffF59E0B;
    static constexpr juce::uint32 clip = 0xffEF4444;
    static constexpr juce::uint32 knob = 0xff2C313A;
};

class CashLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    CashLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

juce::Image loadCashRackLogo();

} // namespace cash
