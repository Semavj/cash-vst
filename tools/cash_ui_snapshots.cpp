#include "plugins/CashRack/CashRackEditor.h"
#include "plugins/CashRack/CashRackProcessor.h"
#include "plugins/common/CashStandaloneEditor.h"
#include "plugins/common/CashStandaloneProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <iostream>

namespace
{
void pumpMessages (int milliseconds)
{
    const auto end = juce::Time::getMillisecondCounter() + static_cast<juce::uint32> (milliseconds);
    while (juce::Time::getMillisecondCounter() < end)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
}

bool writePng (const juce::Image& image, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::FileOutputStream stream (file);
    if (! stream.openedOk())
        return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (image, stream);
}

juce::Image snapshotEditor (juce::AudioProcessorEditor& editor)
{
    // Offscreen snapshot: xvfb often has no window manager, so avoid creating a desktop peer.
    editor.setOpaque (true);
    editor.setVisible (true);
    editor.resized();
    editor.repaint();
    pumpMessages (280);
    auto image = editor.createComponentSnapshot (editor.getLocalBounds(), true, 2.0f);
    if (! image.isValid() || image.getWidth() < 2 || image.getHeight() < 2)
        return {};
    return image;
}

void excite (juce::AudioProcessor& processor)
{
    processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> buffer (2, 256);
    juce::MidiBuffer midi;
    for (int block = 0; block < 48; ++block)
    {
        for (int i = 0; i < 256; ++i)
        {
            const float t = static_cast<float> (block * 256 + i) / 48000.0f;
            const float env = 0.22f + 0.10f * std::sin (2.0f * juce::MathConstants<float>::pi * 2.0f * t);
            const float sample = env * (0.70f * std::sin (2.0f * juce::MathConstants<float>::pi * 196.0f * t)
                                      + 0.18f * std::sin (2.0f * juce::MathConstants<float>::pi * 784.0f * t)
                                      + 0.08f * std::sin (2.0f * juce::MathConstants<float>::pi * 4800.0f * t));
            buffer.setSample (0, i, sample);
            buffer.setSample (1, i, sample * 0.88f);
        }
        processor.processBlock (buffer, midi);
    }
}

juce::String fileStem (const juce::String& moduleId)
{
    auto stem = moduleId.fromFirstOccurrenceOf ("Cash", false, false).toLowerCase();
    if (stem == "deess")
        return "cash_deess";
    return "cash_" + stem;
}

bool capture (juce::AudioProcessorEditor& editor, const juce::File& file)
{
    const auto image = snapshotEditor (editor);
    if (! image.isValid() || ! writePng (image, file))
    {
        std::cerr << "Failed to write " << file.getFullPathName() << std::endl;
        return false;
    }
    std::cout << file.getFullPathName() << "  " << image.getWidth() << "x" << image.getHeight() << std::endl;
    return true;
}
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::File outDir = argc > 1
        ? juce::File (juce::String (argv[1]))
        : juce::File ("/opt/cursor/artifacts/ui-screenshots");
    outDir.createDirectory();

    int written = 0;

    {
        CashRackProcessor rack;
        rack.getEngine().loadPreset (cash::RackPreset::CashLead);
        excite (rack);
        std::unique_ptr<juce::AudioProcessorEditor> editor (rack.createEditor());
        editor->setSize (1600, 1080);
        if (! capture (*editor, outDir.getChildFile ("cash_rack.png")))
            return 1;
        ++written;
    }

    for (const auto& moduleId : cash::allModuleIds())
    {
        cash::CashStandaloneProcessor processor (moduleId);
        excite (processor);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        editor->setSize (1280, 860);
        if (! capture (*editor, outDir.getChildFile (fileStem (moduleId) + ".png")))
            return 1;
        ++written;
    }

    std::cout << "Wrote " << written << " UI screenshots to " << outDir.getFullPathName() << std::endl;
    return written == 15 ? 0 : 1;
}
