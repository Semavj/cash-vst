#include "CashRackEditor.h"

CashRackEditor::CashRackEditor (CashRackProcessor& p)
    : AudioProcessorEditor (p), processor (p), panel (p.getEngine())
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (panel);
    setResizable (true, true);
    setSize (1600, 1080);
}

CashRackEditor::~CashRackEditor()
{
    setLookAndFeel (nullptr);
}

void CashRackEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07080A));
}

void CashRackEditor::resized()
{
    panel.setBounds (getLocalBounds());
}
