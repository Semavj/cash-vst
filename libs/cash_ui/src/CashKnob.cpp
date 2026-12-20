#include "cash/ui/CashKnob.h"
#include "cash/ui/CashHardware.h"

namespace cash
{

CashKnob::CashKnob (const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 15);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
    slider.getProperties().set ("cashStyle", "bakelite");
    slider.getProperties().set ("cashCap", "black");
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffF8FAFC));
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour (0xffF3F4F6));
    addAndMakeVisible (label);
}

void CashKnob::setHardwareStyle (const juce::String& style, const juce::String& cap, juce::Colour ink)
{
    slider.getProperties().set ("cashStyle", style);
    slider.getProperties().set ("cashCap", cap);
    label.setColour (juce::Label::textColourId, ink);
    inkColour = ink;
    repaint();
}

void CashKnob::paint (juce::Graphics& g)
{
    auto rotary = slider.getBounds().toFloat();
    rotary.removeFromBottom (16.0f);
    juce::StringArray marks { "0", "2", "4", "6", "8", "10" };
    CashHardware::paintKnobScale (g, rotary.reduced (1.0f),
                                  juce::MathConstants<float>::pi * 1.2f,
                                  juce::MathConstants<float>::pi * 2.8f,
                                  marks, inkColour);
}

void CashKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (15));
    slider.setBounds (r.reduced (12, 0));
}

} // namespace cash
