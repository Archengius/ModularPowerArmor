// See LICENSE.txt for licensing information

#include "ModularPowerArmorModule.h"
#include "MPAModularPowerArmor.h"

#define LOCTEXT_NAMESPACE "ModularPowerArmor"

void FModularPowerArmorModule::StartupModule()
{
	AMPAModularPowerArmor::BindGlobalDelegates();
}

void FModularPowerArmorModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FModularPowerArmorModule, ModularPowerArmor)