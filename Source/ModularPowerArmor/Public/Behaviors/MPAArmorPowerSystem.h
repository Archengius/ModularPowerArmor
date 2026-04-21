// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPAPowerArmorBehavior.h"
#include "UObject/Interface.h"
#include "MPAArmorPowerSystem.generated.h"

namespace MPAArmorPowerSinkChargingPriorities
{
	static constexpr int32 ConveyorBeltImmunity = 50;
	static constexpr int32 MatterManipulator = 40;
	static constexpr int32 NightVision = 30;
	static constexpr int32 EnergyShield = 20;
	static constexpr int32 Exoskeleton = 10;
	static constexpr int32 Default = 0;
	static constexpr int32 Battery = -10;
}

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMPAArmorPowerSinkInterface : public UInterface
{
	GENERATED_BODY()
};

class MODULARPOWERARMOR_API IMPAArmorPowerSinkInterface
{
	GENERATED_BODY()
public:
	/** Returns the charging priority for this power sink. Sinks with higher priority will be charged first */
	virtual int32 GetChargingPriority() const { return MPAArmorPowerSinkChargingPriorities::Default; }
	/** Returns the maximum rate with which this power sink can be charged (units of energy per second). Returning -1.0f means the charge rate is unlimited */
	virtual float GetMaximumChargeRate() const { return -1.0f; }
	/** Returns true if this power sink represents a battery that can be charged and discharged. Batteries will not be charged by other batteries */
	virtual bool IsBatterySink() const { return false; }

	/** Will be called on the server to transfer energy to the sink in a bulk. Returns the amount of energy actually consumed by the sink */
	virtual float ReceiveEnergy(float EnergyAmount) = 0;

	/** Returns the amount of energy stored in this power sink. This is optional to implement, and is used for UI purposes */
	virtual float GetEnergyStored() const { return 0.0f; }
	/** Returns the maximum energy capacity of this power sink. This is optional to implement, and is used for UI purposes */
	virtual float GetMaxEnergyCapacity() const { return 0.0f; }
protected:
	/** Ensures that power system is created for this power sink. Must be called in Initialize by implementers */
	void CreatePowerSystem();
};

namespace MPAArmorPowerSourceDischargePriorities
{
	static constexpr int32 AmbientEnergyGenerator = 20;
	static constexpr int32 PowerGridAdapter = 10;
	static constexpr int32 Default = 0;
	static constexpr int32 ActiveEnergyGenerator = -10;
	static constexpr int32 Battery = -20;
}

UINTERFACE(MinimalAPI, NotBlueprintable)
class UMPAArmorPowerSourceInterface : public UInterface
{
	GENERATED_BODY()
};

class MODULARPOWERARMOR_API IMPAArmorPowerSourceInterface
{
	GENERATED_BODY()
public:
	/** Returns the priority of this power source relative to other power sources. Power sources with higher priority will be discharged first */
	virtual int32 GetDischargePriority() const { return MPAArmorPowerSourceDischargePriorities::Default; }
	/** Returns the maximum rate with which this power sink can be discharged (units of energy per second). Returning -1.0f means the discharge rate is unlimited */
	virtual float GetMaximumDischargeRate() const { return -1.0f; }
	/** Returns true if this power source represents a battery that can be charged and discharged. Batteries will not charge other batteries */
	virtual bool IsBatterySource() const { return false; }

	/** Returns the maximum amount of energy that can be extracted from this power source */
	virtual float GetMaxExtractedEnergy() const = 0;
	/** Extracts the given amount of energy from the power source. Returns true if energy was extracted, false otherwise */
	virtual bool ExtractEnergy(float EnergyAmount) = 0;
protected:
	/** Ensures that power system is created for this power source. Must be called in Initialize by implementers */
	void CreatePowerSystem();
};

/** Armor behavior created dynamically by the power sources to distribute their energy to the sinks */
UCLASS(BlueprintType, NotBlueprintable)
class MODULARPOWERARMOR_API UMPAArmorPowerSystem : public UMPAPowerArmorBehavior
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	// Begin UMPAPowerArmorBehavior interface
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::Default; }
	virtual void Tick(float DeltaTime) override;
	// End UMPAPowerArmorBehavior interface

	/** Returns the total power stats for this power armor electric system */
	UFUNCTION(BlueprintPure, Category = "Power Armor")
	void GetPowerStats(float& OutTotalPowerStored, float& OutTotalPowerCapacity, float& OutAveragePowerInputOutput) const;

protected:
	UPROPERTY(SaveGame, Replicated)
	float TotalPowerStored{0.0f};
	
	UPROPERTY(SaveGame, Replicated)
	float TotalPowerCapacity{0.0f};
	
	UPROPERTY(SaveGame, Replicated)
	float AveragePowerInputOutput{0.0f};
};
