// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FModularPowerArmorModule : public IModuleInterface
{
public:
	// Begin IModuleInterface
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	// End IModuleInterface
};
