#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cash
{

enum class KnobStyle
{
    Bakelite,
    Knurled,
    ChickenHead
};

enum class KnobCap
{
    Gunmetal,
    Silver,
    Black,
    Red,
    Blue,
    Gold,
    Cream
};

struct HardwarePalette
{
    juce::Colour metal;
    juce::Colour metalDark;
    juce::Colour metalLight;
    juce::Colour ink;
    juce::Colour inkMuted;
    juce::Colour accent;
    juce::Colour vuGlow;
    bool lightPlate = false;
};

HardwarePalette paletteForModule (const juce::String& moduleId);
HardwarePalette rackPalette();

class CashHardware
{
public:
    static juce::Image brushedMetal (const HardwarePalette& palette, int width, int height);

    static void paintFaceplate (juce::Graphics& g, juce::Rectangle<int> bounds,
                                const HardwarePalette& palette,
                                const juce::String& model,
                                const juce::String& badge,
                                bool withEars = true);

    static void paintScrew (juce::Graphics& g, juce::Point<float> centre, float radius, bool hex = false);
    static void paintRackEar (juce::Graphics& g, juce::Rectangle<float> ear, bool left);

    static void paintKnob (juce::Graphics& g, juce::Rectangle<float> bounds,
                           float sliderPos, float startAngle, float endAngle,
                           KnobStyle style, KnobCap cap, juce::Colour pointer);

    static void paintKnobScale (juce::Graphics& g, juce::Rectangle<float> bounds,
                                float startAngle, float endAngle,
                                const juce::StringArray& marks, juce::Colour ink);

    static void paintFader (juce::Graphics& g, juce::Rectangle<float> bounds,
                            float sliderPos, bool vertical, const HardwarePalette& palette);

    static void paintVu (juce::Graphics& g, juce::Rectangle<float> bounds,
                         float amount01, const juce::String& caption,
                         juce::Colour glow, bool gainReduction = true);

    static void paintLedLadder (juce::Graphics& g, juce::Rectangle<float> bounds,
                                float amount01, bool vertical = true);

    static void paintGlass (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour glow);
    static void paintJewel (juce::Graphics& g, juce::Point<float> centre, float radius,
                            juce::Colour colour, bool lit);
    static void paintToggle (juce::Graphics& g, juce::Rectangle<float> bounds, bool on, const juce::String& label, juce::Colour ink);
    static void paintBadge (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& text, const HardwarePalette& palette);
    static void paintTube (juce::Graphics& g, juce::Rectangle<float> bounds, float glow01);
    static void paintSection (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title, const HardwarePalette& palette);
};

class CashChickenHead final : public juce::Component
{
public:
    CashChickenHead (juce::StringArray labels, juce::Colour ink);

    void setIndex (int newIndex, juce::NotificationType notification = juce::dontSendNotification);
    int getIndex() const noexcept { return index; }
    std::function<void (int)> onChange;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    juce::StringArray labels;
    juce::Colour ink;
    int index = 0;
};

} // namespace cash
