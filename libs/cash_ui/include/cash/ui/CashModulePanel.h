#pragma once

#include "cash/ui/CashModuleEditor.h"

namespace cash
{

class CashModulePanel final : public juce::Component
{
public:
    CashModulePanel();
    void setModule (CashModule* module, ParamSetter setter);
    void refreshFromModule();
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    CashModule* module = nullptr;
    std::unique_ptr<CashFaceplate> faceplate;
};

} // namespace cash
