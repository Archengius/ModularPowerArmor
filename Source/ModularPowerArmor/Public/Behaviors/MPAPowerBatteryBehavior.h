// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPAPowerBatteryBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPAPowerBatteryBehavior : public UMPABasicPowerSinkBehavior, public IMPAArmorPowerSourceInterface
{
	GENERATED_BODY()
public:
	UMPAPowerBatteryBehavior();

	// Begin IMPAArmorPowerSinkInterface
	virtual int32 GetChargingPriority() const override { return MPAArmorPowerSinkChargingPriorities::Battery; }
	virtual bool IsBatterySink() const override { return true; }
	virtual float GetMaximumChargeRate() const override { return MaxChargeRate; }
	// End IMPAArmorPowerSinkInterface

	// Begin IMPAArmorPowerSourceInterface
	virtual int32 GetDischargePriority() const override { return MPAArmorPowerSourceDischargePriorities::Battery; }
	virtual bool IsBatterySource() const override { return true; }
	virtual float GetMaximumDischargeRate() const override { return MaxDischargeRate; }
	virtual float GetMaxExtractedEnergy() const override;
	virtual bool ExtractEnergy(float EnergyAmount) override;
	// End IMPAArmorPowerSourceInterface
protected:
	/** Maximum charge rate, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Power Battery")
	float MaxChargeRate{1000.0f};

	/** Maximum discharge rate, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Power Battery")
	float MaxDischargeRate{2500.0f};
};
