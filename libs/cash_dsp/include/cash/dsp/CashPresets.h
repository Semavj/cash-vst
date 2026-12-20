#pragma once

#include "cash/dsp/CashRackEngine.h"

namespace cash
{

void applyFactoryPreset (CashRackEngine& engine, RackPreset preset);
void applyModuleDefaults (CashModule& module);

} // namespace cash
