#pragma once

#include "cash/dsp/CashModules.h"
#include "cash/ui/CashHardware.h"
#include "cash/ui/CashKnob.h"

#include <functional>
#include <memory>

namespace cash
{

using ParamSetter = std::function<void (const juce::String& id, float value)>;

class CashFaceplate : public juce::Component, protected juce::Timer
{
public:
    CashFaceplate (CashModule& module, ParamSetter setter);
    ~CashFaceplate() override;

    void paint (juce::Graphics& g) override;
    virtual void refreshControls();

protected:
    void timerCallback() override;
    void setParam (const char* id, float value);
    float getParam (const char* id) const;
    CashKnob& addKnob (const char* id, const juce::String& label);
    juce::TextButton& addToggle (const char* id, const juce::String& label);
    juce::ComboBox& addChoice (const char* id);
    CashChickenHead& addChicken (const char* id, const juce::StringArray& labels);
    void styleKnob (CashKnob& knob, const char* style, const char* cap);
    void drawPlate (juce::Graphics& g, const char* title, const char* subtitle);
    juce::Rectangle<int> knobRow (int count, int index, int y, int height, int margin = 40) const;
    void drawVu (juce::Graphics& g, juce::Rectangle<float> bounds, float grDb, const juce::String& caption);
    void drawLedBar (juce::Graphics& g, juce::Rectangle<float> bounds, float amount01, juce::Colour colour);
    juce::Rectangle<int> panelBounds() const;

    CashModule& module;
    ParamSetter setter;
    HardwarePalette palette;
    juce::OwnedArray<CashKnob> knobs;
    juce::OwnedArray<juce::TextButton> toggles;
    juce::OwnedArray<juce::ComboBox> choices;
    juce::OwnedArray<CashChickenHead> chickens;
    juce::StringArray knobIds, toggleIds, choiceIds, chickenIds;
    float needle = 0.0f;
};

std::unique_ptr<CashFaceplate> createModuleEditor (CashModule& module, ParamSetter setter);

} // namespace cash
