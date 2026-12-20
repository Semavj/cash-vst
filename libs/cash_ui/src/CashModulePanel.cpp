#include "cash/ui/CashModulePanel.h"
#include "cash/ui/CashLookAndFeel.h"

namespace cash
{

CashModulePanel::CashModulePanel() = default;

void CashModulePanel::setModule (CashModule* newModule, ParamSetter setter)
{
    module = newModule;
    faceplate.reset();
    removeAllChildren();
    if (module != nullptr)
    {
        faceplate = createModuleEditor (*module, std::move (setter));
        addAndMakeVisible (*faceplate);
        resized();
    }
}

void CashModulePanel::refreshFromModule()
{
    if (faceplate != nullptr)
        faceplate->refreshControls();
}

void CashModulePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07080A));
}

void CashModulePanel::resized()
{
    if (faceplate != nullptr)
        faceplate->setBounds (getLocalBounds());
}

} // namespace cash
