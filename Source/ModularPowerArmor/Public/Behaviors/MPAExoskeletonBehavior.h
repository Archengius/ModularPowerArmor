// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPAExoskeletonBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPAExoskeletonBehavior : public UMPABasicPowerSinkBehavior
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
	virtual int32 GetChargingPriority() const override { return MPAArmorPowerSinkChargingPriorities::Exoskeleton; }
	// End IMPAArmorPowerSinkInterface
protected:
	void AddOrUpdateAttributeModifiers();
	
	/** Power consumption when moving laterally, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Exoskeleton")
	float PowerConsumption{200.0f};
	
	/** Power consumption factor when sprinting */
	UPROPERTY(EditAnywhere, Category = "Exoskeleton")
	float SprintPowerConsumptionFactor{2.0f};
	
	/** Additional movement speed granted at 100% efficiency */
	UPROPERTY(EditAnywhere, Category = "Exoskeleton")
	float MovementSpeedBoost{0.3f};

	/** Additional jump height granted at 100% efficiency */
	UPROPERTY(EditAnywhere, Category = "Exoskeleton")
	float JumpHeightBoost{0.15f};

	/** Current efficiency of the exoskeleton. Determined from the available energy, replicated to the client */
	UPROPERTY(SaveGame, Replicated)
	float CurrentEfficiency{0.0f};
};
