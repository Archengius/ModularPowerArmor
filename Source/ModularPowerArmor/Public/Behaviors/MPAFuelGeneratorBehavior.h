// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "FluidPackagingRegistry.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPAFuelGeneratorBehavior.generated.h"

class AFGBuildableGeneratorFuel;

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAFuelGeneratorBehaviorItemState : public FMPABasicPowerBehaviorState
{
	GENERATED_BODY()

	/** Descriptor of the current fuel loaded into the generator */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fuel Generator")
	TSubclassOf<UFGItemDescriptor> CurrentFuelDescriptor;

	/** Amount of fuel currently loaded into the generator */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fuel Generator")
	float CurrentFuelAmount{0.0f};

	/** Amount of fuel that was initially loaded into the generator. Used for nuclear waste production */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fuel Generator")
	int32 InitialFuelAmount{0};
};

UCLASS()
class MODULARPOWERARMOR_API UMPAFuelGeneratorBehavior : public UMPABasicPowerSourceBehavior
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPAPowerArmorBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	// End UMPAPowerArmorBehavior interface

	// Begin IMPAArmorPowerSourceInterface
	virtual int32 GetDischargePriority() const override { return MPAArmorPowerSourceDischargePriorities::ActiveEnergyGenerator; }
	// End IMPAArmorPowerSourceInterface
protected:
	// Begin UMPAPowerArmorBehavior interface
	virtual FFGDynamicStruct AllocateNewItemState() const override;
	virtual void PopulateItemState(FFGDynamicStruct& ItemState) const override;
	// End UMPAPowerArmorBehavior interface

	void CacheGeneratorFuelTypes();
	void CacheLiquidFuelTypeContainers();
	void TryLoadNewFuel();
	void BurnFuel(float DeltaTime);

	/** True if this fuel generator should inherit its fuel types from a given generator class */
	UPROPERTY(EditAnywhere, Category = "Fuel Generator")
	bool bPopulateFuelTypesFromGenerator{false};

	/** Generator class to copy available fuel types from */
	UPROPERTY(EditAnywhere, Category = "Fuel Generator", meta = (EditConditionHides, EditCondition = "bPopulateFuelTypesFromGenerator"))
	TSubclassOf<AFGBuildableGeneratorFuel> FuelGeneratorClass;

	/** Solid fuel types that this generator can process */
	UPROPERTY(EditAnywhere, Category = "Fuel Generator", meta = (EditConditionHides, EditCondition = "!bPopulateFuelTypesFromGenerator"))
	TSet<TSubclassOf<UFGItemDescriptor>> SolidFuelTypes;

	/** Liquid and gas fuel types that this generator can process */
	UPROPERTY(EditAnywhere, Category = "Fuel Generator", meta = (EditConditionHides, EditCondition = "!bPopulateFuelTypesFromGenerator"))
	TSet<TSubclassOf<UFGItemDescriptor>> LiquidFuelTypes;

	/** Amount of power produced per second, in MW */
	UPROPERTY(EditAnywhere, Category = "Fuel Generator")
	float PowerProduction{300.0f};

	UPROPERTY(EditAnywhere, Category = "Fuel Generator", meta = (MustImplement = "/Script/FactoryGame.IFGRecipeProducerInterface"))
	TSoftClassPtr<UObject> UnpackagingRecipeProducer;

	UPROPERTY(SaveGame, Replicated)
	TSubclassOf<UFGItemDescriptor> CurrentFuelDescriptor;

	UPROPERTY(SaveGame, Replicated)
	float CurrentFuelAmount{0.0f};

	UPROPERTY(SaveGame, Replicated)
	int32 InitialFuelAmount{0};

	bool bInitializedFluidContainerTypes{false};

	UPROPERTY()
	TMap<TSubclassOf<UFGItemDescriptor>, FFluidContainerInfo> FluidContainerTypes;
};
