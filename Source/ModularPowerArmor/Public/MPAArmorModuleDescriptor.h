// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "Resources/FGItemDescriptor.h"
#include "MPAArmorModuleDescriptor.generated.h"

class UMPAPowerArmorBehavior;

UCLASS(Blueprintable)
class MODULARPOWERARMOR_API UMPAArmorModuleDescriptor : public UFGItemDescriptor
{
	GENERATED_BODY()
public:
	UMPAArmorModuleDescriptor();

	/** Returns the size of the given armor module when placed in the grid */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static FIntPoint GetModuleSize(TSubclassOf<UMPAArmorModuleDescriptor> Type);
	
	/** Returns the behavior type of the given armor module */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static TSubclassOf<UMPAPowerArmorBehavior> GetArmorBehavior(TSubclassOf<UMPAArmorModuleDescriptor> Type);

	/** Returns the build complexity for this element */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static int32 GetModuleComplexity(TSubclassOf<UMPAArmorModuleDescriptor> Type);

	/** Returns the grid size for the given power armor item descriptor. Returns zero if the descriptor is not power armor */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static FIntPoint GetPowerArmorGridSize(TSubclassOf<UFGItemDescriptor> Type);
protected:
	/** Size of this module in the armor module grid */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Module")
	FIntPoint ModuleGridSize{ForceInit};

	/** Complexity of this module */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Module")
	int32 ModuleComplexity{1};

	/** Power armor behavior granted by this armor module */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Module")
	TSubclassOf<UMPAPowerArmorBehavior> ArmorBehavior;
};
