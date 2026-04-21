// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "ModDeveloperSettings.h"
#include "MPAGameplaySettings.generated.h"

class UFGItemDescriptor;

UCLASS(DefaultConfig, Config = "ModularPowerArmor", DisplayName = "Gameplay Settings")
class MODULARPOWERARMOR_API UMPAGameplaySettings : public UModDeveloperSettings
{
	GENERATED_BODY()
public:
	/** Item descriptor used to refer to any armor workstation */
	UPROPERTY(EditAnywhere, Config, Category = "Gameplay Settings")
	TSoftClassPtr<UFGItemDescriptor> WildcardArmorWorkstationItemDescriptor;
};
