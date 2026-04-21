// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPASolarPanelBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPASolarPanelBehavior : public UMPABasicPowerSourceBehavior
{
	GENERATED_BODY()
public:
	// Begin UMPAPowerArmorBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void Tick(float DeltaTime) override;
	// End UMPAPowerArmorBehavior interface

	// Begin IMPAArmorPowerSourceInterface
	virtual int32 GetDischargePriority() const override { return MPAArmorPowerSourceDischargePriorities::AmbientEnergyGenerator; }
	// End IMPAArmorPowerSourceInterface
protected:
	/** Power generation during the day, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Power Adapter")
	float MaximumPowerGeneration{50.0f};
};

UCLASS(NotBlueprintable)
class MODULARPOWERARMOR_API UMPAPlayerSkyDetectionBehavior : public UMPAPowerArmorBehavior
{
	GENERATED_BODY()
public:
	// Begin UMPAPowerArmorBehavior interface
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::First; }
	virtual void Tick(float DeltaTime) override;
	// End UMPAPowerArmorBehavior interface

	FORCEINLINE bool CanSeeSky() const { return bCanPlayerSeeSky; }
protected:
	UPROPERTY(SaveGame)
	bool bCanPlayerSeeSky{false};
};
