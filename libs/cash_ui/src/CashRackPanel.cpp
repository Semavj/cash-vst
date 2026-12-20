#include "cash/ui/CashRackPanel.h"
#include "cash/ui/CashHardware.h"

namespace cash
{

class CashRackPanel::SlotList final : public juce::Component
{
public:
    SlotList (CashRackEngine& e, std::function<void (int)> onSelect, std::function<void()> onChanged)
        : engine (e), select (std::move (onSelect)), changed (std::move (onChanged)) {}

    void setSelected (int index) { selected = index; repaint(); }

    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xff0B0D10));
        g.fillRect (getLocalBounds());

        for (int i = 0; i < engine.getNumSlots(); ++i)
        {
            auto row = rowBounds (i).toFloat();
            const auto palette = paletteForModule (engine.getSlot (i)->moduleId());
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (row.translated (0.0f, 1.5f), 2.0f);
            g.drawImage (CashHardware::brushedMetal (palette, 96, 40), row, juce::RectanglePlacement::stretchToFit);
            g.setColour (palette.metalLight.withAlpha (0.45f));
            g.drawLine (row.getX(), row.getY() + 1.0f, row.getRight(), row.getY() + 1.0f, 1.0f);
            g.setColour (i == selected ? juce::Colour (0xffF6C453) : juce::Colours::black.withAlpha (0.55f));
            g.drawRect (row, i == selected ? 1.8f : 1.0f);
            CashHardware::paintScrew (g, { row.getX() + 9.0f, row.getCentreY() }, 3.6f, false);
            CashHardware::paintScrew (g, { row.getRight() - 9.0f, row.getCentreY() }, 3.6f, true);
            CashHardware::paintJewel (g, { row.getX() + 24.0f, row.getCentreY() }, 3.6f,
                                      engine.isSlotBypassed (i) ? juce::Colour (0xff6B7280) : juce::Colour (0xff22C55E),
                                      ! engine.isSlotBypassed (i));
            g.setColour (palette.inkMuted);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText ("::", juce::Rectangle<float> (row.getRight() - 28.0f, row.getY(), 16.0f, row.getHeight()),
                        juce::Justification::centred);
            g.setColour (palette.ink);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            juce::String label = juce::String (i + 1).paddedLeft ('0', 2) + "  " + engine.getSlot (i)->displayName();
            if (engine.isSlotSolo (i))
                label += "  SOLO";
            if (engine.isSlotBypassed (i))
                label += "  BYP";
            g.drawText (label, row.reduced (34.0f, 0.0f), juce::Justification::centredLeft);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragFrom = slotAt (e.y);
        if (dragFrom >= 0 && select)
            select (dragFrom);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int to = slotAt (e.y);
        if (dragFrom >= 0 && to >= 0 && to != dragFrom)
        {
            engine.moveSlot (dragFrom, to);
            dragFrom = to;
            if (select)
                select (to);
            if (changed)
                changed();
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent&) override { dragFrom = -1; }

private:
    juce::Rectangle<int> rowBounds (int i) const
    {
        return { 4, 4 + i * 42, getWidth() - 8, 38 };
    }

    int slotAt (int y) const
    {
        const int i = (y - 4) / 42;
        return (i >= 0 && i < engine.getNumSlots()) ? i : -1;
    }

    CashRackEngine& engine;
    std::function<void (int)> select;
    std::function<void()> changed;
    int selected = 0;
    int dragFrom = -1;
};

CashRackPanel::CashRackPanel (CashRackEngine& e)
    : engine (e)
{
    addAndMakeVisible (header);
    header.setTitle ("Cash Rack");
    header.presetBox.addItem ("Init", 1);
    header.presetBox.addItem ("Cash Lead", 2);
    header.presetBox.addItem ("Cash Adlibs", 3);
    header.presetBox.addItem ("Cash Throws", 4);
    header.presetBox.addItem ("Cash Master Bus", 5);
    header.presetBox.setSelectedId (2, juce::dontSendNotification);
    header.presetBox.onChange = [this]
    {
        engine.loadPreset (static_cast<RackPreset> (header.presetBox.getSelectedItemIndex()));
        refresh();
        if (onStateChanged) onStateChanged();
    };
    header.bypassButton.onClick = [this]
    {
        engine.setBypassed (header.bypassButton.getToggleState());
    };

    slotList = std::make_unique<SlotList> (engine, [this] (int i) { selectSlot (i); }, [this]
    {
        if (onStateChanged) onStateChanged();
    });
    addAndMakeVisible (*slotList);
    addAndMakeVisible (modulePanel);

    for (auto* b : { &addButton, &removeButton, &bypassButton, &soloButton })
        addAndMakeVisible (*b);
    addAndMakeVisible (addBox);
    int id = 1;
    for (const auto& moduleId : allModuleIds())
        addBox.addItem (moduleId, id++);
    addBox.setSelectedId (1, juce::dontSendNotification);

    addButton.onClick = [this]
    {
        engine.addSlot (addBox.getText().toStdString());
        refresh();
        if (onStateChanged) onStateChanged();
    };
    removeButton.onClick = [this]
    {
        engine.removeSlot (selectedSlot);
        selectedSlot = juce::jlimit (0, std::max (0, engine.getNumSlots() - 1), selectedSlot);
        refresh();
        if (onStateChanged) onStateChanged();
    };
    bypassButton.setClickingTogglesState (true);
    soloButton.setClickingTogglesState (true);
    bypassButton.onClick = [this]
    {
        engine.setSlotBypass (selectedSlot, bypassButton.getToggleState());
        slotList->repaint();
    };
    soloButton.onClick = [this]
    {
        engine.setSlotSolo (selectedSlot, soloButton.getToggleState());
        slotList->repaint();
    };

    for (auto* k : { &shine, &level, &deess, &grit, &space, &width, &output, &parallel, &delaySend, &verbSend, &fxWidth })
    {
        k->slider.setRange (0.0, 1.0, 0.01);
        k->slider.setValue (0.5, juce::dontSendNotification);
        k->setHardwareStyle ("knurled", "silver", juce::Colour (0xffF3F4F6));
        addAndMakeVisible (*k);
    }
    parallel.slider.setValue (engine.getParallelMix(), juce::dontSendNotification);
    delaySend.slider.setValue (engine.getDelaySend(), juce::dontSendNotification);
    verbSend.slider.setValue (engine.getVerbSend(), juce::dontSendNotification);
    fxWidth.slider.setValue (engine.getFxWidth(), juce::dontSendNotification);

    auto macroChanged = [this]
    {
        RackMacros m;
        m.shine = static_cast<float> (shine.slider.getValue());
        m.level = static_cast<float> (level.slider.getValue());
        m.deess = static_cast<float> (deess.slider.getValue());
        m.grit = static_cast<float> (grit.slider.getValue());
        m.space = static_cast<float> (space.slider.getValue());
        m.width = static_cast<float> (width.slider.getValue());
        m.output = static_cast<float> (output.slider.getValue());
        engine.setMacros (m);
        engine.setParallelMix (static_cast<float> (parallel.slider.getValue()));
        engine.setDelaySend (static_cast<float> (delaySend.slider.getValue()));
        engine.setVerbSend (static_cast<float> (verbSend.slider.getValue()));
        engine.setFxWidth (static_cast<float> (fxWidth.slider.getValue()));
        modulePanel.refreshFromModule();
    };
    for (auto* k : { &shine, &level, &deess, &grit, &space, &width, &output, &parallel, &delaySend, &verbSend, &fxWidth })
        k->slider.onValueChange = macroChanged;

    refresh();
    startTimerHz (24);
}

CashRackPanel::~CashRackPanel() = default;

void CashRackPanel::selectSlot (int index)
{
    selectedSlot = index;
    slotList->setSelected (index);
    auto* module = engine.getSlot (index);
    modulePanel.setModule (module, [this, module] (const juce::String& id, float value)
    {
        if (module != nullptr)
            module->setParameter (id.toStdString(), value);
        if (onStateChanged) onStateChanged();
    });
    bypassButton.setToggleState (engine.isSlotBypassed (index), juce::dontSendNotification);
    soloButton.setToggleState (engine.isSlotSolo (index), juce::dontSendNotification);
}

void CashRackPanel::refresh()
{
    slotList->repaint();
    selectSlot (juce::jlimit (0, std::max (0, engine.getNumSlots() - 1), selectedSlot));
    const auto macros = engine.getMacros();
    shine.slider.setValue (macros.shine, juce::dontSendNotification);
    level.slider.setValue (macros.level, juce::dontSendNotification);
    deess.slider.setValue (macros.deess, juce::dontSendNotification);
    grit.slider.setValue (macros.grit, juce::dontSendNotification);
    space.slider.setValue (macros.space, juce::dontSendNotification);
    width.slider.setValue (macros.width, juce::dontSendNotification);
    output.slider.setValue (macros.output, juce::dontSendNotification);
    parallel.slider.setValue (engine.getParallelMix(), juce::dontSendNotification);
    delaySend.slider.setValue (engine.getDelaySend(), juce::dontSendNotification);
    verbSend.slider.setValue (engine.getVerbSend(), juce::dontSendNotification);
    fxWidth.slider.setValue (engine.getFxWidth(), juce::dontSendNotification);
}

void CashRackPanel::timerCallback()
{
    const auto m = engine.meters();
    header.inputMeter.setLevels (m.inputDbL, m.inputDbR);
    header.outputMeter.setLevels (m.outputDbL, m.outputDbR, m.gainReductionDb);
}

void CashRackPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07080A));
    auto bounds = getLocalBounds().toFloat();

    auto leftRail = bounds.removeFromLeft (26.0f);
    auto rightRail = bounds.removeFromRight (26.0f);
    auto paintRail = [&g] (juce::Rectangle<float> rail)
    {
        juce::ColourGradient steel (juce::Colour (0xffE5E7EB), rail.getX(), rail.getY(),
                                    juce::Colour (0xff4B5563), rail.getRight(), rail.getBottom(), false);
        g.setGradientFill (steel);
        g.fillRect (rail);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRect (rail, 1.0f);
        for (float y = rail.getY() + 16.0f; y < rail.getBottom() - 12.0f; y += 28.0f)
        {
            auto hole = juce::Rectangle<float> (rail.getCentreX() - 5.0f, y, 10.0f, 16.0f);
            g.setColour (juce::Colour (0xff111418));
            g.fillRoundedRectangle (hole, 4.0f);
            g.setColour (juce::Colour (0xff9CA3AF));
            g.drawRoundedRectangle (hole.reduced (0.5f), 3.5f, 1.0f);
        }
    };
    paintRail (leftRail);
    paintRail (rightRail);

    g.setColour (juce::Colour (0xff12151A));
    g.fillRect (bounds);

    auto macroBay = juce::Rectangle<int> (34, 86, getWidth() - 68, 118);
    CashHardware::paintFaceplate (g, macroBay, rackPalette(), "MASTER MACROS", juce::String::fromUTF8 ("CASH RACK  ·  1U"), false);

    auto sendBay = juce::Rectangle<int> (getWidth() - 214, 212, 180, getHeight() - 228);
    CashHardware::paintFaceplate (g, sendBay, paletteForModule ("CashBus"), "SENDS", "CR-BUS", false);

    auto bay = juce::Rectangle<int> (34, 212, 228, getHeight() - 228);
    CashHardware::paintFaceplate (g, bay, rackPalette(), "RACK BAY", "LOADED", false);
}

void CashRackPanel::resized()
{
    auto r = getLocalBounds().reduced (26, 0);
    header.setBounds (r.removeFromTop (82));
    auto macros = r.removeFromTop (122).reduced (12, 18);
    const int mw = macros.getWidth() / 7;
    shine.setBounds (macros.removeFromLeft (mw));
    level.setBounds (macros.removeFromLeft (mw));
    deess.setBounds (macros.removeFromLeft (mw));
    grit.setBounds (macros.removeFromLeft (mw));
    space.setBounds (macros.removeFromLeft (mw));
    width.setBounds (macros.removeFromLeft (mw));
    output.setBounds (macros);

    auto lanes = r.removeFromRight (188).reduced (10, 48);
    parallel.setBounds (lanes.removeFromTop (108));
    delaySend.setBounds (lanes.removeFromTop (108));
    verbSend.setBounds (lanes.removeFromTop (108));
    fxWidth.setBounds (lanes.removeFromTop (108));

    auto left = r.removeFromLeft (236).reduced (8, 28);
    auto buttons = left.removeFromBottom (70);
    addBox.setBounds (buttons.removeFromTop (28));
    auto row = buttons;
    addButton.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (2));
    removeButton.setBounds (row.reduced (2));
    auto slotButtons = left.removeFromBottom (28);
    bypassButton.setBounds (slotButtons.removeFromLeft (slotButtons.getWidth() / 2).reduced (2));
    soloButton.setBounds (slotButtons.reduced (2));
    slotList->setBounds (left);
    modulePanel.setBounds (r.reduced (6, 4));
}

void CashRackPanel::rebuildMacros() {}

} // namespace cash
