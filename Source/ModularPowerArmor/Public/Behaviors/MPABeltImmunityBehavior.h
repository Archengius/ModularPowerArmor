// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPABeltImmunityBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPABeltImmunityBehavior : public UMPABasicPowerSinkBehavior
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPABasicPowerSinkBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay() override;
	// End UMPABasicPowerSinkBehavior interface

	// Begin IMPAArmorPowerSinkInterface
	virtual int32 GetChargingPriority() const override { return MPAArmorPowerSinkChargingPriorities::ConveyorBeltImmunity; }
	// End IMPAArmorPowerSinkInterface
protected:
	void AddOrUpdateAttributeModifiers();

	/** Power consumption when moving laterally, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Exoskeleton")
	float PowerConsumption{50.0f};

	UPROPERTY(SaveGame, Replicated)
	bool bIsImmuneToConveyorBelts{false};
};
