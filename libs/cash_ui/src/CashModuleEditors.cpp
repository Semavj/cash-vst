#include "cash/ui/CashModuleEditor.h"
#include "cash/ui/CashHardware.h"
#include "cash/ui/CashLookAndFeel.h"

#include <cmath>

namespace cash
{

namespace
{
float xForFreq (float freq, float width)
{
    const float t = std::log (juce::jlimit (20.0f, 20000.0f, freq) / 20.0f) / std::log (1000.0f);
    return t * width;
}

float freqForX (float x, float width)
{
    const float t = juce::jlimit (0.0f, 1.0f, x / std::max (1.0f, width));
    return 20.0f * std::pow (1000.0f, t);
}

juce::String noteName (float hz)
{
    if (hz < 70.0f)
        return "--";
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int midi = juce::jlimit (0, 127, static_cast<int> (std::round (dsp::hzToMidi (hz))));
    return juce::String (names[midi % 12]) + juce::String (midi / 12 - 1);
}

const char* styleFor (const juce::String& moduleId)
{
    if (moduleId == "CashComp" || moduleId == "CashSat" || moduleId == "CashMaster")
        return "bakelite";
    if (moduleId == "CashDelay")
        return "bakelite";
    return "knurled";
}

const char* capFor (const juce::String& moduleId, int index)
{
    if (moduleId == "CashEQ")
    {
        static const char* caps[] = { "silver", "gold", "red", "blue", "cream", "silver", "gold" };
        return caps[index % 7];
    }
    if (moduleId == "CashComp") return index == 0 ? "cream" : "black";
    if (moduleId == "CashSat") return index == 0 ? "black" : "cream";
    if (moduleId == "CashMaster") return "cream";
    return "silver";
}
}

CashFaceplate::CashFaceplate (CashModule& m, ParamSetter s)
    : module (m), setter (std::move (s)), palette (paletteForModule (m.moduleId()))
{
    startTimerHz (30);
}

CashFaceplate::~CashFaceplate() = default;

void CashFaceplate::setParam (const char* id, float value)
{
    module.setParameter (id, value);
    if (setter)
        setter (id, value);
}

float CashFaceplate::getParam (const char* id) const
{
    return module.getParameter (id);
}

juce::Rectangle<int> CashFaceplate::panelBounds() const
{
    return getLocalBounds().reduced (36, 8);
}

void CashFaceplate::styleKnob (CashKnob& knob, const char* style, const char* cap)
{
    knob.setHardwareStyle (style, cap, palette.ink);
    knob.slider.getProperties().set ("cashModule", module.moduleId());
}

CashKnob& CashFaceplate::addKnob (const char* id, const juce::String& label)
{
    auto* knob = knobs.add (new CashKnob (label));
    const auto layout = module.parameterLayout();
    for (const auto& desc : layout)
    {
        if (juce::String (desc.id) == id)
        {
            knob->slider.setRange (desc.minValue, desc.maxValue, desc.step > 0.0f ? desc.step : 0.0);
            break;
        }
    }
    knob->slider.setValue (getParam (id), juce::dontSendNotification);
    knob->slider.onValueChange = [this, id, slider = &knob->slider]
    {
        setParam (id, static_cast<float> (slider->getValue()));
    };
    styleKnob (*knob, styleFor (module.moduleId()), capFor (module.moduleId(), knobs.size() - 1));
    addAndMakeVisible (knob);
    knobIds.add (id);
    return *knob;
}

juce::TextButton& CashFaceplate::addToggle (const char* id, const juce::String& label)
{
    auto* button = toggles.add (new juce::TextButton (label));
    button->setClickingTogglesState (true);
    button->setToggleState (getParam (id) >= 0.5f, juce::dontSendNotification);
    button->onClick = [this, id, button]
    {
        setParam (id, button->getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (button);
    toggleIds.add (id);
    return *button;
}

juce::ComboBox& CashFaceplate::addChoice (const char* id)
{
    auto* box = choices.add (new juce::ComboBox());
    for (const auto& desc : module.parameterLayout())
    {
        if (juce::String (desc.id) == id && desc.choices != nullptr)
        {
            for (int i = 0; i < desc.choiceCount; ++i)
                box->addItem (desc.choices[i], i + 1);
            box->setSelectedItemIndex (static_cast<int> (getParam (id) + 0.5f), juce::dontSendNotification);
        }
    }
    box->onChange = [this, id, box]
    {
        setParam (id, static_cast<float> (box->getSelectedItemIndex()));
    };
    addAndMakeVisible (box);
    choiceIds.add (id);
    return *box;
}

CashChickenHead& CashFaceplate::addChicken (const char* id, const juce::StringArray& labels)
{
    auto* chicken = chickens.add (new CashChickenHead (labels, palette.ink));
    chicken->setIndex (static_cast<int> (getParam (id) + 0.5f));
    chicken->onChange = [this, id] (int index) { setParam (id, static_cast<float> (index)); };
    addAndMakeVisible (chicken);
    chickenIds.add (id);
    return *chicken;
}

void CashFaceplate::refreshControls()
{
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->slider.setValue (getParam (knobIds[i].toRawUTF8()), juce::dontSendNotification);
    for (int i = 0; i < toggles.size(); ++i)
        toggles[i]->setToggleState (getParam (toggleIds[i].toRawUTF8()) >= 0.5f, juce::dontSendNotification);
    for (int i = 0; i < choices.size(); ++i)
        choices[i]->setSelectedItemIndex (static_cast<int> (getParam (choiceIds[i].toRawUTF8()) + 0.5f), juce::dontSendNotification);
    for (int i = 0; i < chickens.size(); ++i)
        chickens[i]->setIndex (static_cast<int> (getParam (chickenIds[i].toRawUTF8()) + 0.5f));
}

void CashFaceplate::timerCallback()
{
    needle += (module.meters().gainReductionDb - needle) * 0.18f;
    repaint();
}

void CashFaceplate::paint (juce::Graphics& g)
{
    drawPlate (g, module.displayName(), "CASH AUDIO");
}

void CashFaceplate::drawPlate (juce::Graphics& g, const char* title, const char* subtitle)
{
    CashHardware::paintFaceplate (g, getLocalBounds(), palette,
                                  juce::String::fromUTF8 (title),
                                  juce::String::fromUTF8 (subtitle));
}

juce::Rectangle<int> CashFaceplate::knobRow (int count, int index, int y, int height, int margin) const
{
    const int usable = juce::jmax (1, getWidth() - margin * 2);
    const int w = usable / juce::jmax (1, count);
    return { margin + index * w, y, w - 4, height };
}

void CashFaceplate::drawVu (juce::Graphics& g, juce::Rectangle<float> bounds, float grDb, const juce::String& caption)
{
    CashHardware::paintVu (g, bounds, juce::jlimit (0.0f, 1.0f, grDb / 20.0f), caption, palette.vuGlow, true);
}

void CashFaceplate::drawLedBar (juce::Graphics& g, juce::Rectangle<float> bounds, float amount01, juce::Colour)
{
    CashHardware::paintLedLadder (g, bounds, amount01, true);
}

class EqFaceplate final : public CashFaceplate
{
public:
    EqFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addChicken ("mode", { "CHAN", "TEL" });
        addKnob ("hpfFreq", "HPF");
        addKnob ("airGain", "AIR");
        styleKnob (*knobs.getLast(), "knurled", "gold");
        addKnob ("airFreq", "AIR FREQ");
        addToggle ("hpfSlope", "24 dB");
        addKnob ("telHpf", "TEL HPF");
        addKnob ("telLpf", "TEL LPF");
        for (int b = 1; b <= 7; ++b)
            addKnob (("b" + juce::String (b) + "Gain").toRawUTF8(), "B" + juce::String (b));
        addKnob ("lpfFreq", "LPF");
        addKnob ("airQ", "AIR Q");
        addKnob ("drive", "DRIVE");
        addKnob ("analog", "ANALOG");
        addKnob ("output", "OUTPUT");
        for (int b = 1; b <= 7; ++b)
            addKnob (("b" + juce::String (b) + "Q").toRawUTF8(), "Q" + juce::String (b));
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash EQ", "CASH AUDIO  ·  MODEL CR-EQ");
        auto graph = graphBounds();
        CashHardware::paintGlass (g, graph, juce::Colour (0xff7DD3FC));
        auto screen = graph.reduced (8.0f);

        auto* eq = dynamic_cast<CashEQ*> (&module);
        const auto tel = module.telemetry();
        juce::Path spectrum, curve;
        for (int i = 0; i < CashTelemetry::kSpectrumBins; ++i)
        {
            const float x = screen.getX() + screen.getWidth() * (static_cast<float> (i) + 0.5f) / CashTelemetry::kSpectrumBins;
            const float y = juce::jmap (juce::jlimit (-90.0f, 0.0f, tel.spectrum[i]), -90.0f, 0.0f, screen.getBottom(), screen.getY());
            if (i == 0) spectrum.startNewSubPath (x, y); else spectrum.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xff67E8F9).withAlpha (0.35f));
        g.strokePath (spectrum, juce::PathStrokeType (1.2f));

        if (eq != nullptr)
        {
            for (int i = 0; i <= 140; ++i)
            {
                const float freq = freqForX (screen.getWidth() * static_cast<float> (i) / 140.0f, screen.getWidth());
                const float db = eq->magnitudeDb (freq);
                const float x = screen.getX() + screen.getWidth() * static_cast<float> (i) / 140.0f;
                const float y = juce::jmap (juce::jlimit (-18.0f, 18.0f, db), -18.0f, 18.0f, screen.getBottom() - 6.0f, screen.getY() + 6.0f);
                if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
            }
            g.setColour (juce::Colour (0xffFDE68A));
            g.strokePath (curve, juce::PathStrokeType (2.0f));
        }

        for (int b = 1; b <= 7; ++b)
        {
            const float freq = getParam (("b" + juce::String (b) + "Freq").toRawUTF8());
            const float gain = getParam (("b" + juce::String (b) + "Gain").toRawUTF8());
            const float x = screen.getX() + xForFreq (freq, screen.getWidth());
            const float y = juce::jmap (gain, -18.0f, 18.0f, screen.getBottom() - 6.0f, screen.getY() + 6.0f);
            CashHardware::paintJewel (g, { x, y }, 4.5f, juce::Colour (0xffF8FAFC), true);
        }

        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 52.0f }, 5.0f, juce::Colour (0xffF59E0B), true);
        g.setColour (palette.ink);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText ("AIR BAND", getWidth() - 168, 44, 96, 16, juce::Justification::centredRight);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 42, 96, 80);
        toggles[0]->setBounds (142, 50, 68, 28);
        knobs[1]->setBounds (getWidth() - 132, 44, 90, 112);
        knobs[2]->setBounds (getWidth() - 224, 50, 84, 100);
        knobs[13]->setBounds (getWidth() - 316, 54, 80, 96);
        const int margin = 36;
        const int top = getHeight() - 248;
        const int count = 12;
        const int w = (getWidth() - margin * 2) / count;
        knobs[0]->setBounds (margin, top, w - 2, 112);
        knobs[3]->setBounds (margin + w, top, w - 2, 112);
        knobs[4]->setBounds (margin + w * 2, top, w - 2, 112);
        knobs[12]->setBounds (margin + w * 3, top, w - 2, 112);
        for (int i = 0; i < 7; ++i)
            knobs[5 + i]->setBounds (margin + (i + 4) * w, top + 2, w - 2, 108);
        knobs[14]->setBounds (margin + 11 * w, top, w - 2, 112);
        const int qy = getHeight() - 128;
        const int qw = (getWidth() - margin * 2) / 9;
        for (int i = 0; i < 7; ++i)
            knobs[17 + i]->setBounds (margin + i * qw, qy, qw - 2, 112);
        knobs[15]->setBounds (margin + 7 * qw, qy, qw - 2, 112);
        knobs[16]->setBounds (margin + 8 * qw, qy, qw - 2, 112);
    }

    void mouseDown (const juce::MouseEvent& e) override { dragBand (e); }
    void mouseDrag (const juce::MouseEvent& e) override { dragBand (e); }

private:
    juce::Rectangle<float> graphBounds() const
    {
        return { 40.0f, 156.0f, static_cast<float> (getWidth() - 80), static_cast<float> (getHeight() - 420) };
    }

    void dragBand (const juce::MouseEvent& e)
    {
        auto graph = graphBounds().reduced (8.0f);
        if (! graph.contains (e.position))
            return;
        int best = 1;
        float bestDist = 1.0e9f;
        for (int b = 1; b <= 7; ++b)
        {
            const float freq = getParam (("b" + juce::String (b) + "Freq").toRawUTF8());
            const float x = graph.getX() + xForFreq (freq, graph.getWidth());
            const float d = std::abs (x - e.position.x);
            if (d < bestDist) { bestDist = d; best = b; }
        }
        const float freq = freqForX (e.position.x - graph.getX(), graph.getWidth());
        const float gain = juce::jmap (e.position.y, graph.getBottom() - 6.0f, graph.getY() + 6.0f, -18.0f, 18.0f);
        setParam (("b" + juce::String (best) + "Freq").toRawUTF8(), freq);
        setParam (("b" + juce::String (best) + "Gain").toRawUTF8(), juce::jlimit (-18.0f, 18.0f, gain));
        refreshControls();
        repaint();
    }
};

class CompFaceplate final : public CashFaceplate
{
public:
    CompFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addChicken ("mode", { "OPTO", "FET", "VCA", "MB" });
        addKnob ("threshold", "PEAK REDUCTION");
        addKnob ("makeup", "GAIN");
        addKnob ("attack", "ATTACK");
        addKnob ("release", "RELEASE");
        addKnob ("mix", "MIX");
        addChoice ("fetRatio");
        choices[0]->setVisible (false);
        addKnob ("lowThresh", "LOW");
        addKnob ("midThresh", "MID");
        addKnob ("highThresh", "HIGH");
        addKnob ("ratio", "RATIO");
        addKnob ("knee", "KNEE");
        addKnob ("input", "INPUT");
        addKnob ("output", "OUTPUT");
        addKnob ("scHpf", "SC HPF");
        addKnob ("hold", "HOLD");
        addKnob ("link", "LINK");
        addChoice ("detector");
        addKnob ("xoverLow", "LOW X");
        addKnob ("xoverHigh", "HIGH X");
        for (int i = 0; i < 5; ++i)
        {
            auto* b = ratioButtons.add (new juce::TextButton (ratioNames[i]));
            b->onClick = [this, i]
            {
                setParam ("fetRatio", static_cast<float> (i));
                refreshControls();
            };
            addAndMakeVisible (b);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const int mode = static_cast<int> (getParam ("mode") + 0.5f);
        const char* names[] = { "CASH AUDIO  ·  MODEL CR-2A", "CASH AUDIO  ·  MODEL CR-76", "CASH AUDIO  ·  MODEL CR-VCA", "CASH AUDIO  ·  MODEL CR-MB" };
        drawPlate (g, "Cash Comp", names[juce::jlimit (0, 3, mode)]);
        const float vuW = juce::jmin (360.0f, getWidth() * 0.34f);
        drawVu (g, { getWidth() * 0.5f - vuW * 0.5f, 48.0f, vuW, 210.0f }, needle, "GAIN REDUCTION");
        CashHardware::paintJewel (g, { 48.0f, 54.0f }, 5.5f, juce::Colour (0xffF59E0B), true);
        CashHardware::paintSection (g, { 36.0f, 268.0f, 188.0f, static_cast<float> (getHeight() - 292) }, "PEAK REDUCTION", palette);
        CashHardware::paintSection (g, { static_cast<float> (getWidth()) - 224.0f, 268.0f, 188.0f, static_cast<float> (getHeight() - 292) }, "MAKEUP GAIN", palette);
        drawLedBar (g, { getWidth() * 0.5f - 150.0f, 270.0f, 18.0f, 120.0f }, needle / 18.0f, {});
        drawLedBar (g, { getWidth() * 0.5f + 132.0f, 270.0f, 18.0f, 120.0f },
                    juce::jlimit (0.0f, 1.0f, (module.meters().outputDbL + 36.0f) / 36.0f), {});
        g.setColour (palette.inkMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText ("GR", static_cast<int> (getWidth() * 0.5f - 158.0f), 392, 34, 14, juce::Justification::centred);
        g.drawText ("OUT", static_cast<int> (getWidth() * 0.5f + 124.0f), 392, 34, 14, juce::Justification::centred);

        if (mode == 3)
        {
            const auto tel = module.telemetry();
            for (int b = 0; b < 3; ++b)
                drawLedBar (g, { 168.0f + b * 26.0f, 64.0f, 16.0f, 140.0f }, tel.extra[b] / 18.0f, {});
        }
    }

    void resized() override
    {
        const int mode = static_cast<int> (getParam ("mode") + 0.5f);
        chickens[0]->setBounds (40, 64, 124, 112);
        knobs[0]->setBounds (48, 276, 164, juce::jmax (120, getHeight() - 590));
        knobs[1]->setBounds (getWidth() - 212, 276, 164, juce::jmax (120, getHeight() - 590));
        const int rowY = getHeight() - 292;
        knobs[2]->setBounds (knobRow (5, 0, rowY, 118, 230));
        knobs[3]->setBounds (knobRow (5, 1, rowY, 118, 230));
        knobs[4]->setBounds (knobRow (5, 2, rowY, 118, 230));
        knobs[8]->setBounds (knobRow (5, 3, rowY, 118, 230));
        knobs[9]->setBounds (knobRow (5, 4, rowY, 118, 230));
        choices[1]->setBounds (getWidth() / 2 - 48, 250, 96, 24);
        for (int i = 0; i < 5; ++i)
        {
            ratioButtons[i]->setVisible (mode == 1);
            ratioButtons[i]->setBounds (40 + i * 64, getHeight() - 36, 58, 24);
        }
        const bool mb = mode == 3;
        knobs[5]->setVisible (mb);
        knobs[6]->setVisible (mb);
        knobs[7]->setVisible (mb);
        knobs[15]->setVisible (mb);
        knobs[16]->setVisible (mb);
        knobs[5]->setBounds (250, 64, 78, 100);
        knobs[6]->setBounds (328, 64, 78, 100);
        knobs[7]->setBounds (406, 64, 78, 100);
        knobs[15]->setBounds (484, 64, 78, 100);
        knobs[16]->setBounds (562, 64, 78, 100);
        const int utilY = getHeight() - 168;
        for (int i = 0; i < 5; ++i)
            knobs[10 + i]->setBounds (knobRow (5, i, utilY, 112, 230));
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        const int ratio = static_cast<int> (getParam ("fetRatio") + 0.5f);
        for (int i = 0; i < ratioButtons.size(); ++i)
            ratioButtons[i]->setToggleState (i == ratio, juce::dontSendNotification);
        resized();
    }

private:
    juce::OwnedArray<juce::TextButton> ratioButtons;
    const char* ratioNames[5] = { "4:1", "8:1", "12:1", "20:1", "ALL" };
};

class TuneFaceplate final : public CashFaceplate
{
public:
    TuneFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addChoice ("key");
        addChoice ("scale");
        addKnob ("retune", "RETUNE");
        addKnob ("humanize", "HUMANIZE");
        addKnob ("amount", "FLEX");
        addKnob ("formant", "FORMANT");
        addKnob ("transpose", "TRANSPOSE");
        addKnob ("fine", "FINE");
        addKnob ("speed", "SPEED");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Tune", "CASH AUDIO  ·  MODEL CR-TUNE");
        auto glass = juce::Rectangle<float> (40.0f, 78.0f, static_cast<float> (getWidth() - 80), 168.0f);
        CashHardware::paintGlass (g, glass, juce::Colour (0xff67E8F9));
        const auto tel = module.telemetry();
        g.setColour (juce::Colour (0xff67E8F9));
        g.setFont (juce::Font (juce::FontOptions (46.0f, juce::Font::bold)));
        g.drawText (noteName (tel.extra[0]), 56, 90, 170, 64, juce::Justification::centredLeft);
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        g.setColour (juce::Colour (0xffE0F2FE));
        g.drawText ("TARGET  " + noteName (tel.extra[1]), 230, 100, 200, 22, juce::Justification::centredLeft);
        g.drawText (juce::String (tel.extra[3], 1) + " cents", 230, 126, 200, 22, juce::Justification::centredLeft);

        auto bar = juce::Rectangle<float> (56.0f, 196.0f, static_cast<float> (getWidth() - 112), 18.0f);
        g.setColour (juce::Colour (0xff123028));
        g.fillRoundedRectangle (bar, 3.0f);
        const float cents = juce::jlimit (-50.0f, 50.0f, tel.extra[3]);
        const float x = bar.getCentreX() + cents / 50.0f * bar.getWidth() * 0.5f;
        g.setColour (juce::Colour (std::abs (cents) < 8.0f ? 0xff34D399 : 0xffF59E0B));
        g.fillRect (x - 2.0f, bar.getY() - 3.0f, 4.0f, bar.getHeight() + 6.0f);

        const int key = static_cast<int> (getParam ("key") + 0.5f);
        const int scale = static_cast<int> (getParam ("scale") + 0.5f);
        static const int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int minor[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const float keyW = (getWidth() - 80.0f) / 12.0f;
        for (int i = 0; i < 12; ++i)
        {
            bool on = scale == 0;
            if (scale == 1)
                for (int d : major) on = on || ((key + d) % 12) == i;
            static const int penta[5] = { 0, 2, 4, 7, 9 };
            static const int blues[6] = { 0, 3, 5, 6, 7, 10 };
            static const int dorian[7] = { 0, 2, 3, 5, 7, 9, 10 };
            if (scale == 2)
                for (int d : minor) on = on || ((key + d) % 12) == i;
            if (scale == 3)
                for (int d : penta) on = on || ((key + d) % 12) == i;
            if (scale == 4)
                for (int d : blues) on = on || ((key + d) % 12) == i;
            if (scale == 5)
                for (int d : dorian) on = on || ((key + d) % 12) == i;
            auto keyRect = juce::Rectangle<float> (40.0f + i * keyW, 262.0f, keyW - 5.0f, 78.0f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRoundedRectangle (keyRect.translated (0.0f, 1.5f), 3.0f);
            juce::ColourGradient keyFace (on ? juce::Colour (0xffFDE68A) : juce::Colour (0xffE5E7EB),
                                          keyRect.getX(), keyRect.getY(),
                                          on ? juce::Colour (0xffB45309) : juce::Colour (0xff6B7280),
                                          keyRect.getX(), keyRect.getBottom(), false);
            g.setGradientFill (keyFace);
            g.fillRoundedRectangle (keyRect, 3.0f);
            g.setColour (juce::Colour (0xff111827));
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            g.drawText (names[i], keyRect, juce::Justification::centred);
        }
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xff22C55E), true);
    }

    void resized() override
    {
        choices[0]->setBounds (40, 44, 88, 26);
        choices[1]->setBounds (134, 44, 140, 26);
        for (int i = 0; i < 4; ++i)
            knobs[i]->setBounds (knobRow (4, i, getHeight() - 300, 132, 40));
        for (int i = 0; i < 4; ++i)
            knobs[4 + i]->setBounds (knobRow (4, i, getHeight() - 164, 140, 40));
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.y < 262 || e.y > 340)
            return;
        const float keyW = (getWidth() - 80.0f) / 12.0f;
        const int note = juce::jlimit (0, 11, static_cast<int> ((e.x - 40) / keyW));
        setParam ("key", static_cast<float> (note));
        refreshControls();
    }
};

class LevelFaceplate final : public CashFaceplate
{
public:
    LevelFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        auto makeFader = [this] (const char* id, const juce::String& name)
        {
            auto* slider = faders.add (new juce::Slider());
            slider->setSliderStyle (juce::Slider::LinearVertical);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 18);
            slider->getProperties().set ("cashModule", "CashLevel");
            for (const auto& desc : module.parameterLayout())
                if (juce::String (desc.id) == id)
                    slider->setRange (desc.minValue, desc.maxValue, desc.step);
            slider->setValue (getParam (id), juce::dontSendNotification);
            slider->onValueChange = [this, id, slider] { setParam (id, static_cast<float> (slider->getValue())); };
            addAndMakeVisible (slider);
            auto* label = labels.add (new juce::Label ({}, name));
            label->setJustificationType (juce::Justification::centred);
            label->setColour (juce::Label::textColourId, palette.ink);
            addAndMakeVisible (label);
            ids.add (id);
        };
        makeFader ("gate", "GATE");
        makeFader ("amount", "LEVEL");
        makeFader ("output", "OUTPUT");
        addKnob ("attack", "ATTACK");
        addKnob ("release", "RELEASE");
        addKnob ("ratio", "RATIO");
        addKnob ("makeup", "MAKEUP");
        addKnob ("gateRange", "RANGE");
        addKnob ("scHpf", "SC HPF");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Level", "CASH AUDIO  ·  MODEL CR-LVL");
        const char* gateTicks[] = { "-20", "-32", "-44", "-56", "-68", "-80" };
        const char* levelTicks[] = { "1.0", "0.8", "0.6", "0.4", "0.2", "0.0" };
        const char* outTicks[] = { "+18", "+10", "0", "-6", "-12", "-18" };
        const char* const* scales[] = { gateTicks, levelTicks, outTicks };
        const int w = (getWidth() - 120) / 3;
        for (int f = 0; f < 3; ++f)
        {
            const float x = 40.0f + f * static_cast<float> (w) + static_cast<float> (w) * 0.5f;
            g.setColour (palette.inkMuted);
            g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
            for (int i = 0; i < 6; ++i)
            {
                const float y = 92.0f + i * ((getHeight() - 210.0f) / 5.0f);
                g.drawLine (x + 28.0f, y, x + 40.0f, y, 1.0f);
                g.drawText (scales[f][i], juce::Rectangle<float> (x + 42.0f, y - 7.0f, 32.0f, 14.0f), juce::Justification::centredLeft);
            }
        }
        drawLedBar (g, { static_cast<float> (getWidth()) - 78.0f, 88.0f, 22.0f, static_cast<float> (getHeight() - 170) },
                    needle / 18.0f, {});
        g.setColour (palette.ink);
        g.drawText ("GR", getWidth() - 86, getHeight() - 74, 38, 16, juce::Justification::centred);
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xff22C55E), needle > 0.4f);
    }

    void resized() override
    {
        const int w = (getWidth() - 120) / 3;
        for (int i = 0; i < 3; ++i)
        {
            labels[i]->setBounds (40 + i * w, 52, w, 20);
            faders[i]->setBounds (40 + i * w + w / 2 - 42, 78, 84, getHeight() - 250);
        }
        for (int i = 0; i < 6; ++i)
            knobs[i]->setBounds (knobRow (6, i, getHeight() - 168, 140, 40));
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        for (int i = 0; i < faders.size(); ++i)
            faders[i]->setValue (getParam (ids[i].toRawUTF8()), juce::dontSendNotification);
    }

private:
    juce::OwnedArray<juce::Slider> faders;
    juce::OwnedArray<juce::Label> labels;
    juce::StringArray ids;
};

class GateFaceplate final : public CashFaceplate
{
public:
    GateFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        fader.setSliderStyle (juce::Slider::LinearVertical);
        fader.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        fader.getProperties().set ("cashModule", "CashGate");
        fader.setRange (-80.0, 0.0, 0.1);
        fader.setValue (getParam ("threshold"), juce::dontSendNotification);
        fader.onValueChange = [this] { setParam ("threshold", static_cast<float> (fader.getValue())); };
        addAndMakeVisible (fader);
        addKnob ("reduction", "REDUCTION");
        addKnob ("attack", "ATTACK");
        addKnob ("release", "RELEASE");
        addChicken ("mode", { "BB", "TONE" });
        addKnob ("hold", "HOLD");
        addKnob ("hysteresis", "HYST");
        addKnob ("range", "RANGE");
        addKnob ("scHpf", "SC HPF");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Gate", "CASH AUDIO  ·  MODEL CR-GATE");
        drawLedBar (g, { static_cast<float> (getWidth()) - 78.0f, 78.0f, 22.0f, static_cast<float> (getHeight() - 270) },
                    needle / 40.0f, {});
        g.setColour (palette.ink);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText ("NOISE FLOOR", getWidth() - 168, 56, 110, 16, juce::Justification::centredRight);
        CashHardware::paintJewel (g, { 52.0f, 54.0f }, 5.0f, juce::Colour (0xff22C55E), needle < 1.0f);
        CashHardware::paintSection (g, { static_cast<float> (getWidth()) * 0.5f - 48.0f, 78.0f, 96.0f, static_cast<float> (getHeight() - 270) }, "THRESH", palette);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 48, 100, 92);
        fader.setBounds (getWidth() / 2 - 42, 96, 84, getHeight() - 360);
        for (int i = 0; i < 8; ++i)
            knobs[i]->setBounds (knobRow (8, i, getHeight() - 168, 140, 36));
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        fader.setValue (getParam ("threshold"), juce::dontSendNotification);
    }

private:
    juce::Slider fader;
};

class DeEssFaceplate final : public CashFaceplate
{
public:
    DeEssFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("freq", "FREQ");
        addKnob ("threshold", "THRESH");
        addKnob ("range", "RANGE");
        addChicken ("mode", { "SPLIT", "WIDE" });
        addToggle ("listen", "LISTEN");
        addKnob ("attack", "ATTACK");
        addKnob ("release", "RELEASE");
        addKnob ("q", "BAND Q");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash DeEss", "CASH AUDIO  ·  MODEL CR-DS");
        auto radar = juce::Rectangle<float> (40.0f, 118.0f, static_cast<float> (getWidth() - 80), 210.0f);
        CashHardware::paintGlass (g, radar, juce::Colour (0xffF59E0B));
        const auto tel = module.telemetry();
        const float freq = getParam ("freq");
        const float x = radar.getX() + 12.0f + (freq - 3000.0f) / 7000.0f * (radar.getWidth() - 24.0f);
        g.setColour (juce::Colour (0xffF59E0B).withAlpha (0.25f + juce::jlimit (0.0f, 0.55f, tel.extra[0] * 4.0f)));
        g.fillEllipse (x - 28.0f, radar.getCentreY() - 28.0f, 56.0f, 56.0f);
        g.setColour (juce::Colour (0xffFDE68A));
        g.drawVerticalLine (static_cast<int> (x), radar.getY() + 10.0f, radar.getBottom() - 10.0f);
        drawLedBar (g, { radar.getRight() - 34.0f, radar.getY() + 16.0f, 16.0f, radar.getHeight() - 32.0f },
                    tel.extra[2] / 12.0f, {});
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xffF59E0B), tel.extra[2] > 0.4f);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 42, 108, 72);
        toggles[0]->setBounds (156, 52, 78, 28);
        for (int i = 0; i < 3; ++i)
            knobs[i]->setBounds (knobRow (3, i, getHeight() - 300, 132, 48));
        for (int i = 0; i < 4; ++i)
            knobs[3 + i]->setBounds (knobRow (4, i, getHeight() - 164, 140, 40));
    }
};

class SatFaceplate final : public CashFaceplate
{
public:
    SatFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("drive", "DRIVE");
        addKnob ("tone", "SHEEN");
        addKnob ("mix", "MIX");
        addChicken ("character", { "TUBE", "TAPE", "EXC", "LOFI", "CON", "FUZZ" });
        addChoice ("oversample");
        addChoice ("character");
        addKnob ("bits", "BITS");
        addKnob ("downsample", "RATE");
        addKnob ("input", "INPUT");
        addKnob ("output", "OUTPUT");
        addKnob ("bias", "BIAS");
        addKnob ("even", "EVEN");
        addKnob ("body", "BODY");
        addKnob ("air", "AIR");
        addToggle ("character", "LO-FI");
        toggles[0]->onClick = [this]
        {
            setParam ("character", toggles[0]->getToggleState() ? 3.0f : 0.0f);
            refreshControls();
        };
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Sat", "CASH AUDIO  ·  MODEL CR-SAT");
        const float mid = getWidth() * 0.5f;
        CashHardware::paintTube (g, { mid - 170.0f, 48.0f, 340.0f, 210.0f }, 0.35f + getParam ("drive"));
        drawVu (g, { static_cast<float> (getWidth()) - 292.0f, 52.0f, 240.0f, 176.0f }, 4.0f + getParam ("drive") * 8.0f, "OUTPUT");
        auto curve = juce::Rectangle<float> (40.0f, 52.0f, juce::jmin (220.0f, mid - 230.0f), 168.0f);
        CashHardware::paintGlass (g, curve, juce::Colour (0xffF59E0B));
        juce::Path p;
        const float drive = getParam ("drive");
        auto screen = curve.reduced (10.0f);
        for (int i = 0; i <= 80; ++i)
        {
            const float x = -1.0f + 2.0f * static_cast<float> (i) / 80.0f;
            const float y = dsp::tubeShape (x, drive);
            const float px = screen.getX() + screen.getWidth() * static_cast<float> (i) / 80.0f;
            const float py = screen.getCentreY() - y * screen.getHeight() * 0.38f;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (juce::Colour (0xffFDBA74));
        g.strokePath (p, juce::PathStrokeType (2.0f));
        CashHardware::paintJewel (g, { 52.0f, 54.0f }, 5.0f, juce::Colour (0xffF97316), true);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 268, 250, 100);
        choices[0]->setBounds (300, 292, 84, 26);
        choices[1]->setBounds (392, 292, 110, 26);
        toggles[0]->setBounds (510, 292, 74, 26);
        for (int i = 0; i < 6; ++i)
            knobs[i]->setBounds (knobRow (6, i, getHeight() - 300, 128, 36));
        for (int i = 0; i < 5; ++i)
            knobs[6 + i]->setBounds (knobRow (5, i, getHeight() - 164, 136, 36));
    }
};

class DelayFaceplate final : public CashFaceplate
{
public:
    DelayFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addChicken ("note", { "1/2", "1/4", "1/8", "1/16", "SLAP", "FREE" });
        addKnob ("feedback", "FEEDBACK");
        addKnob ("mix", "MIX");
        addKnob ("hpf", "HPF");
        addKnob ("lpf", "LPF");
        addKnob ("warmth", "TAPE");
        addToggle ("pingpong", "PING PONG");
        addKnob ("timeMs", "TIME");
        addKnob ("modRate", "MOD RATE");
        addKnob ("modDepth", "MOD");
        addKnob ("duck", "DUCK");
        addKnob ("width", "WIDTH");
        addKnob ("drive", "DRIVE");
        addKnob ("output", "OUTPUT");
        const char* notes[] = { "1/2", "1/4", "1/8", "1/16", "SLAP", "FREE" };
        for (int i = 0; i < 6; ++i)
        {
            auto* b = noteButtons.add (new juce::TextButton (notes[i]));
            b->onClick = [this, i] { setParam ("note", static_cast<float> (i)); refreshControls(); };
            addAndMakeVisible (b);
        }
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Delay", "CASH AUDIO  ·  MODEL CR-DLY");
        auto display = juce::Rectangle<float> (getWidth() * 0.5f - 150.0f, 52.0f, 300.0f, 128.0f);
        CashHardware::paintGlass (g, display, juce::Colour (0xff86EFAC));
        g.setColour (juce::Colour (0xff86EFAC));
        g.setFont (juce::Font (juce::FontOptions (42.0f, juce::Font::bold)));
        const int note = static_cast<int> (getParam ("note") + 0.5f);
        const char* notes[] = { "1/2", "1/4", "1/8", "1/16", "SLAP", "FREE" };
        g.drawText (notes[juce::jlimit (0, 5, note)], display, juce::Justification::centred);
        CashHardware::paintJewel (g, { 52.0f, 54.0f }, 5.0f, juce::Colour (0xff22C55E), true);
        CashHardware::paintToggle (g, { static_cast<float> (getWidth()) - 120.0f, 58.0f, 70.0f, 52.0f },
                                   getParam ("pingpong") >= 0.5f, "PONG", palette.ink);
        drawVu (g, { getWidth() * 0.5f - 130.0f, 244.0f, 260.0f, 150.0f },
                6.0f + getParam ("warmth") * 10.0f, "TAPE");
        drawLedBar (g, { getWidth() * 0.5f + 150.0f, 260.0f, 18.0f, 120.0f }, getParam ("feedback"), {});
        g.setColour (palette.inkMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText ("FBK", static_cast<int> (getWidth() * 0.5f + 136.0f), 384, 46, 14, juce::Justification::centred);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 56, 130, 120);
        toggles[0]->setBounds (getWidth() - 130, 118, 90, 26);
        const int noteW = (getWidth() - 96) / 6;
        for (int i = 0; i < 6; ++i)
            noteButtons[i]->setBounds (48 + i * noteW, 196, noteW - 8, 30);
        for (int i = 0; i < 6; ++i)
            knobs[i]->setBounds (knobRow (6, i, getHeight() - 300, 128, 36));
        for (int i = 0; i < 6; ++i)
            knobs[6 + i]->setBounds (knobRow (6, i, getHeight() - 164, 136, 36));
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        const int note = static_cast<int> (getParam ("note") + 0.5f);
        for (int i = 0; i < noteButtons.size(); ++i)
            noteButtons[i]->setToggleState (i == note, juce::dontSendNotification);
    }

private:
    juce::OwnedArray<juce::TextButton> noteButtons;
};

class VerbFaceplate final : public CashFaceplate
{
public:
    VerbFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addChicken ("mode", { "HALL", "PLATE", "ROOM", "CHAMB", "SPR" });
        addKnob ("decay", "DECAY");
        addKnob ("predelay", "PRE-DELAY");
        addKnob ("damping", "DAMPING");
        addKnob ("width", "WIDTH");
        addKnob ("mix", "MIX");
        addKnob ("hpf", "HPF");
        addKnob ("lpf", "LPF");
        addKnob ("size", "SIZE");
        addKnob ("diffusion", "DIFFUSE");
        addKnob ("modRate", "MOD RATE");
        addKnob ("modDepth", "MOD");
        addKnob ("output", "OUTPUT");

        auto make = [this] (const char* id)
        {
            auto* slider = faders.add (new juce::Slider());
            slider->setSliderStyle (juce::Slider::LinearVertical);
            slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider->getProperties().set ("cashModule", "CashVerb");
            for (const auto& desc : module.parameterLayout())
                if (juce::String (desc.id) == id)
                    slider->setRange (desc.minValue, desc.maxValue, desc.step);
            slider->setValue (getParam (id), juce::dontSendNotification);
            slider->onValueChange = [this, id, slider] { setParam (id, static_cast<float> (slider->getValue())); };
            addAndMakeVisible (slider);
        };
        make ("decay");
        make ("mix");
        make ("width");
    }

    void paint (juce::Graphics& g) override
    {
        const int mode = static_cast<int> (getParam ("mode") + 0.5f);
        const char* models[] = { "CASH AUDIO  ·  MODEL CR-224", "CASH AUDIO  ·  MODEL CR-PLT", "CASH AUDIO  ·  MODEL CR-ROOM", "CASH AUDIO  ·  MODEL CR-CHM", "CASH AUDIO  ·  MODEL CR-SPR" };
        drawPlate (g, "Cash Verb", models[juce::jlimit (0, 4, mode)]);
        auto area = juce::Rectangle<float> (214.0f, 52.0f, static_cast<float> (getWidth() - 258), static_cast<float> (getHeight() - 370));
        CashHardware::paintGlass (g, area, juce::Colour (0xff93C5FD));
        juce::Path tail;
        const float decay = getParam ("decay");
        auto screen = area.reduced (12.0f);
        for (int i = 0; i <= 80; ++i)
        {
            const float t = static_cast<float> (i) / 80.0f * std::max (0.2f, decay);
            const float db = juce::jlimit (-60.0f, 0.0f, -60.0f * (t / std::max (0.2f, decay)));
            const float x = screen.getX() + screen.getWidth() * static_cast<float> (i) / 80.0f;
            const float y = juce::jmap (db, -60.0f, 0.0f, screen.getBottom() - 4.0f, screen.getY() + 4.0f);
            if (i == 0) tail.startNewSubPath (x, y); else tail.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xff93C5FD));
        g.strokePath (tail, juce::PathStrokeType (2.0f));
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xffF59E0B), true);
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 72.0f, 54.0f }, 5.0f, juce::Colour (0xff60A5FA), getParam ("mode") < 0.5f);
    }

    void resized() override
    {
        chickens[0]->setBounds (40, 48, 156, 118);
        faders[0]->setBounds (42, 176, 48, getHeight() - 500);
        faders[1]->setBounds (94, 176, 48, getHeight() - 500);
        faders[2]->setBounds (146, 176, 48, getHeight() - 500);
        const int left = 214;
        const int usable = getWidth() - left - 36;
        const int w = usable / 6;
        for (int i = 0; i < 6; ++i)
            knobs[i]->setBounds (left + i * w, getHeight() - 292, w - 4, 124);
        for (int i = 0; i < 6; ++i)
            knobs[6 + i]->setBounds (left + i * w, getHeight() - 160, w - 4, 132);
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        faders[0]->setValue (getParam ("decay"), juce::dontSendNotification);
        faders[1]->setValue (getParam ("mix"), juce::dontSendNotification);
        faders[2]->setValue (getParam ("width"), juce::dontSendNotification);
    }

private:
    juce::OwnedArray<juce::Slider> faders;
};

class FlangeFaceplate final : public CashFaceplate
{
public:
    FlangeFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("rate", "RATE");
        addKnob ("depth", "DEPTH");
        addKnob ("feedback", "FEEDBACK");
        addKnob ("mix", "MIX");
        addKnob ("stereo", "STEREO");
        addToggle ("sync", "TAPE / SYNC");
        addKnob ("manual", "MANUAL");
        addKnob ("tone", "TONE");
        addKnob ("output", "OUTPUT");
        addChoice ("shape");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Flange", "CASH AUDIO  ·  MODEL CR-FLG");
        auto area = juce::Rectangle<float> (40.0f, 56.0f, static_cast<float> (getWidth() - 80), static_cast<float> (getHeight() - 370));
        CashHardware::paintGlass (g, area, juce::Colour (0xff5EEAD4));
        const float phase = module.telemetry().extra[0];
        juce::Path comb;
        auto screen = area.reduced (12.0f);
        for (int i = 0; i <= 120; ++i)
        {
            const float x = screen.getX() + screen.getWidth() * static_cast<float> (i) / 120.0f;
            const float y = screen.getCentreY() + std::sin ((static_cast<float> (i) * 0.25f) + phase * 6.28f) * 42.0f * getParam ("depth");
            if (i == 0) comb.startNewSubPath (x, y); else comb.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xff5EEAD4));
        g.strokePath (comb, juce::PathStrokeType (2.0f));
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xff2DD4BF), true);
    }

    void resized() override
    {
        toggles[0]->setBounds (40, 48, 110, 28);
        choices[0]->setBounds (160, 48, 110, 28);
        for (int i = 0; i < 4; ++i)
            knobs[i]->setBounds (knobRow (4, i, getHeight() - 300, 132, 36));
        for (int i = 0; i < 4; ++i)
            knobs[4 + i]->setBounds (knobRow (4, i, getHeight() - 164, 140, 36));
    }
};

class DoubleFaceplate final : public CashFaceplate
{
public:
    DoubleFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("detune", "DETUNE");
        addKnob ("delay", "OFFSET");
        addKnob ("width", "WIDTH");
        addKnob ("panDepth", "AUTOPAN");
        addKnob ("panRate", "PAN RATE");
        addKnob ("mix", "MIX");
        addKnob ("voices", "VOICES");
        addKnob ("tone", "TONE");
        addKnob ("spread", "SPREAD");
        addKnob ("feedback", "FEEDBACK");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Double", "CASH AUDIO  ·  MODEL CR-DBL");
        auto scope = juce::Rectangle<float> (getWidth() * 0.5f - 150.0f, 52.0f, 300.0f, static_cast<float> (getHeight() - 370));
        CashHardware::paintGlass (g, scope, juce::Colour (0xff5EEAD4));
        auto screen = scope.reduced (16.0f);
        g.setColour (juce::Colour (0xff5EEAD4).withAlpha (0.35f));
        g.drawEllipse (screen, 1.0f);
        g.drawLine (screen.getCentreX(), screen.getY(), screen.getCentreX(), screen.getBottom());
        g.drawLine (screen.getX(), screen.getCentreY(), screen.getRight(), screen.getCentreY());
        const float corr = module.telemetry().extra[0];
        const float width = getParam ("width");
        g.setColour (juce::Colour (0xff99F6E4));
        g.drawLine (screen.getCentreX(), screen.getCentreY(),
                    screen.getCentreX() + corr * 70.0f, screen.getCentreY() - width * 40.0f, 2.0f);
        g.setColour (palette.ink);
        g.drawText ("CORR " + juce::String (corr, 2), screen.toNearestInt().removeFromBottom (18), juce::Justification::centred);
        CashHardware::paintJewel (g, { 52.0f, 54.0f }, 5.0f, juce::Colour (0xff2DD4BF), true);
    }

    void resized() override
    {
        for (int i = 0; i < 6; ++i)
            knobs[i]->setBounds (knobRow (6, i, getHeight() - 300, 128, 32));
        for (int i = 0; i < 5; ++i)
            knobs[6 + i]->setBounds (knobRow (5, i, getHeight() - 164, 140, 32));
    }
};

class BusFaceplate final : public CashFaceplate
{
public:
    BusFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("threshold", "THRESH");
        addKnob ("blend", "FET / OPTO");
        addKnob ("scHpf", "SC HPF");
        addKnob ("mix", "PARALLEL");
        addKnob ("makeup", "MAKEUP");
        addKnob ("fetAttack", "FET ATK");
        addKnob ("fetRelease", "FET REL");
        addKnob ("optoAttack", "OPTO ATK");
        addKnob ("optoRelease", "OPTO REL");
        addKnob ("fetRatio", "FET RATIO");
        addKnob ("optoRatio", "OPTO RATIO");
        addKnob ("drive", "DRIVE");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Bus", "CASH AUDIO  ·  MODEL CR-BUS");
        const float vuW = juce::jmin (280.0f, getWidth() * 0.26f);
        drawVu (g, { 52.0f, 50.0f, vuW, 196.0f }, needle, "SMASH GR");
        CashHardware::paintVu (g, { static_cast<float> (getWidth()) - vuW - 52.0f, 50.0f, vuW, 196.0f },
                               juce::jlimit (0.0f, 1.0f, (module.meters().outputDbL + 20.0f) / 24.0f),
                               "OUTPUT", juce::Colour (0xff93C5FD), false);
        drawLedBar (g, { getWidth() * 0.5f - 12.0f, 70.0f, 24.0f, 150.0f }, needle / 18.0f, {});
        CashHardware::paintJewel (g, { 52.0f, 54.0f }, 5.0f, juce::Colour (0xff38BDF8), true);
        CashHardware::paintToggle (g, { getWidth() * 0.5f - 30.0f, 230.0f, 60.0f, 48.0f }, true, "IN", palette.ink);
    }

    void resized() override
    {
        for (int i = 0; i < 5; ++i)
            knobs[i]->setBounds (knobRow (5, i, getHeight() - 300, 128, 36));
        for (int i = 0; i < 8; ++i)
            knobs[5 + i]->setBounds (knobRow (8, i, getHeight() - 164, 136, 28));
    }
};

class LimitFaceplate final : public CashFaceplate
{
public:
    LimitFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        auto make = [this] (const char* id)
        {
            auto* slider = faders.add (new juce::Slider());
            slider->setSliderStyle (juce::Slider::LinearVertical);
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 18);
            slider->getProperties().set ("cashModule", "CashLimit");
            for (const auto& desc : module.parameterLayout())
                if (juce::String (desc.id) == id)
                    slider->setRange (desc.minValue, desc.maxValue, desc.step);
            slider->setValue (getParam (id), juce::dontSendNotification);
            slider->onValueChange = [this, id, slider] { setParam (id, static_cast<float> (slider->getValue())); };
            addAndMakeVisible (slider);
        };
        make ("release");
        make ("ceiling");
        addToggle ("truePeak", "TRUE PEAK");
        addKnob ("lookahead", "LOOKAHEAD");
        addKnob ("input", "INPUT");
        addKnob ("link", "LINK");
        addKnob ("attack", "ATTACK");
        addKnob ("output", "OUTPUT");
        addChoice ("style");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Limit", "CASH AUDIO  ·  MODEL CR-L2");
        drawLedBar (g, { 70.0f, 88.0f, 22.0f, static_cast<float> (getHeight() - 280) },
                    juce::jlimit (0.0f, 1.0f, (module.meters().outputDbL + 24.0f) / 24.0f), {});
        drawLedBar (g, { static_cast<float> (getWidth()) - 92.0f, 88.0f, 22.0f, static_cast<float> (getHeight() - 280) },
                    needle / 12.0f, {});
        const bool locked = std::abs (getParam ("ceiling") + 0.1f) < 0.02f;
        g.setColour (palette.ink);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (locked ? "-0.1 dBTP LOCK" : "CEILING OPEN", getWidth() / 2 - 80, 52, 160, 18, juce::Justification::centred);
        g.drawText ("PEAK", 58, getHeight() - 72, 46, 16, juce::Justification::centred);
        g.drawText ("ATTEN", getWidth() - 108, 48, 54, 16, juce::Justification::centred);
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.5f, juce::Colour (0xffEF4444), needle > 0.2f);
    }

    void resized() override
    {
        toggles[0]->setBounds (40, 48, 100, 28);
        faders[0]->setBounds (getWidth() / 2 - 130, 88, 84, getHeight() - 270);
        faders[1]->setBounds (getWidth() / 2 + 46, 88, 84, getHeight() - 270);
        choices[0]->setBounds (150, 48, 100, 28);
        knobs[0]->setBounds (getWidth() - 250, 96, 112, 124);
        for (int i = 0; i < 4; ++i)
            knobs[1 + i]->setBounds (knobRow (4, i, getHeight() - 164, 136, 120));
    }

    void refreshControls() override
    {
        CashFaceplate::refreshControls();
        faders[0]->setValue (getParam ("release"), juce::dontSendNotification);
        faders[1]->setValue (getParam ("ceiling"), juce::dontSendNotification);
    }

private:
    juce::OwnedArray<juce::Slider> faders;
};

class MasterFaceplate final : public CashFaceplate
{
public:
    MasterFaceplate (CashModule& m, ParamSetter s) : CashFaceplate (m, std::move (s))
    {
        addKnob ("weight", "WEIGHT");
        addKnob ("mid", "MID SCULPT");
        addKnob ("glue", "GLUE");
        addKnob ("sheen", "SHEEN");
        addKnob ("width", "WIDTH");
        addKnob ("ceiling", "CEILING");
        addKnob ("input", "INPUT");
        addKnob ("weightFreq", "WT FREQ");
        addKnob ("midFreq", "MID FREQ");
        addKnob ("sheenFreq", "SH FREQ");
        addKnob ("glueAttack", "GLUE ATK");
        addKnob ("glueRelease", "GLUE REL");
        addKnob ("bassMono", "BASS MONO");
        addKnob ("output", "OUTPUT");
    }

    void paint (juce::Graphics& g) override
    {
        drawPlate (g, "Cash Master", "CASH AUDIO  ·  MODEL CR-MST");
        const auto tel = module.telemetry();
        const float vuW = juce::jmin (260.0f, getWidth() * 0.24f);
        CashHardware::paintVu (g, { 44.0f, 48.0f, vuW, 196.0f },
                               juce::jlimit (0.0f, 1.0f, (tel.extra[2] + 24.0f) / 28.0f), "LEFT", palette.vuGlow, false);
        CashHardware::paintVu (g, { 52.0f + vuW, 48.0f, vuW, 196.0f },
                               juce::jlimit (0.0f, 1.0f, (tel.extra[2] + 24.0f) / 28.0f), "RIGHT", palette.vuGlow, false);
        const float glassX = 68.0f + vuW * 2.0f;
        auto glass = juce::Rectangle<float> (glassX, 52.0f, static_cast<float> (getWidth()) - glassX - 48.0f, 176.0f);
        CashHardware::paintGlass (g, glass, juce::Colour (0xffF6C453));
        g.setColour (juce::Colour (0xffFDE68A));
        g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
        g.drawText (juce::String (tel.extra[2], 1) + " LUFS", glass.reduced (12.0f), juce::Justification::centred);
        drawLedBar (g, { glassX + 8.0f, 240.0f, 18.0f, 86.0f }, tel.extra[0] / 6.0f, {});
        drawLedBar (g, { glassX + 34.0f, 240.0f, 18.0f, 86.0f }, tel.extra[1] / 6.0f, {});
        g.setColour (palette.ink);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText ("GLUE", static_cast<int> (glassX + 58.0f), 248, 50, 14, juce::Justification::centredLeft);
        g.drawText ("PEAK", static_cast<int> (glassX + 58.0f), 286, 50, 14, juce::Justification::centredLeft);
        CashHardware::paintJewel (g, { static_cast<float> (getWidth()) - 52.0f, 54.0f }, 5.0f, juce::Colour (0xffEF4444), tel.extra[1] > 0.2f);
    }

    void resized() override
    {
        for (int i = 0; i < 7; ++i)
            knobs[i]->setBounds (knobRow (7, i, getHeight() - 300, 128, 28));
        for (int i = 0; i < 7; ++i)
            knobs[7 + i]->setBounds (knobRow (7, i, getHeight() - 164, 136, 28));
    }
};

std::unique_ptr<CashFaceplate> createModuleEditor (CashModule& module, ParamSetter setter)
{
    const auto id = juce::String (module.moduleId());
    if (id == "CashEQ") return std::make_unique<EqFaceplate> (module, std::move (setter));
    if (id == "CashComp") return std::make_unique<CompFaceplate> (module, std::move (setter));
    if (id == "CashTune") return std::make_unique<TuneFaceplate> (module, std::move (setter));
    if (id == "CashLevel") return std::make_unique<LevelFaceplate> (module, std::move (setter));
    if (id == "CashGate") return std::make_unique<GateFaceplate> (module, std::move (setter));
    if (id == "CashDeEss") return std::make_unique<DeEssFaceplate> (module, std::move (setter));
    if (id == "CashSat") return std::make_unique<SatFaceplate> (module, std::move (setter));
    if (id == "CashDelay") return std::make_unique<DelayFaceplate> (module, std::move (setter));
    if (id == "CashVerb") return std::make_unique<VerbFaceplate> (module, std::move (setter));
    if (id == "CashFlange") return std::make_unique<FlangeFaceplate> (module, std::move (setter));
    if (id == "CashDouble") return std::make_unique<DoubleFaceplate> (module, std::move (setter));
    if (id == "CashBus") return std::make_unique<BusFaceplate> (module, std::move (setter));
    if (id == "CashLimit") return std::make_unique<LimitFaceplate> (module, std::move (setter));
    if (id == "CashMaster") return std::make_unique<MasterFaceplate> (module, std::move (setter));
    return std::make_unique<CashFaceplate> (module, std::move (setter));
}

} // namespace cash
