#include "CashStandaloneEditor.h"

namespace cash
{

CashStandaloneEditor::CashStandaloneEditor (CashStandaloneProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (header);
    addAndMakeVisible (panel);
    header.setTitle (processor.getName());
    header.presetBox.addItem ("Default", 1);
    header.presetBox.setSelectedId (1, juce::dontSendNotification);
    header.bypassButton.onClick = [this]
    {
        processor.toggleBypassFromUi (header.bypassButton.getToggleState());
    };
    header.compareButton.onClick = [this]
    {
        processor.storeCompareSlot (showingB);
        showingB = ! showingB;
        processor.recallCompareSlot (showingB);
        panel.refreshFromModule();
    };

    panel.setModule (&processor.getModule(), [this] (const juce::String& id, float value)
    {
        if (auto* param = processor.apvts.getParameter (id))
        {
            const auto range = processor.apvts.getParameterRange (id);
            param->setValueNotifyingHost (range.convertTo0to1 (value));
        }
        processor.getModule().setParameter (id.toStdString(), value);
    });

    setSize (1280, 860);
    startTimerHz (24);
}

CashStandaloneEditor::~CashStandaloneEditor()
{
    setLookAndFeel (nullptr);
}

void CashStandaloneEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07080A));
}

void CashStandaloneEditor::resized()
{
    auto r = getLocalBounds();
    header.setBounds (r.removeFromTop (82));
    panel.setBounds (r.reduced (6, 4));
}

void CashStandaloneEditor::timerCallback()
{
    const auto m = processor.getModule().meters();
    header.inputMeter.setLevels (m.inputDbL, m.inputDbR);
    header.outputMeter.setLevels (m.outputDbL, m.outputDbR, m.gainReductionDb);
}

} // namespace cash
