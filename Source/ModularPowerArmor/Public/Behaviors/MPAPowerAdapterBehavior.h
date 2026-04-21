// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPAPowerArmorBehavior.h"
#include "MPAPowerAdapterBehavior.generated.h"

class UFGPowerInfoComponent;
class AFGBuildableRailroadTrack;
class UFGPowerConnectionComponent;

UCLASS()
class MODULARPOWERARMOR_API UMPAPowerAdapterBehavior : public UMPABasicPowerSourceBehavior
{
	GENERATED_BODY()
public:
	// Begin UMPAPowerAdapterBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	// End UMPAPowerAdapterBehavior interface
	
	// Begin IMPAArmorPowerSourceInterface
	virtual int32 GetDischargePriority() const override { return MPAArmorPowerSourceDischargePriorities::PowerGridAdapter; }
	// End IMPAArmorPowerSourceInterface

	virtual float GetMaximumReceivedEnergy() const;
	virtual void ReceiveEnergy(float EnergyAmount);
	
	FORCEINLINE float GetMaximumChargeRate() const { return MaximumChargeRate; }
	FORCEINLINE float GetPowerGridConnectionRange() const { return PowerGridConnectionRange; }
protected:
	/** Maximum charge rate for this adapter in MW/s */
	UPROPERTY(EditAnywhere, Category = "Power Adapter")
	float MaximumChargeRate{200.0f};
	
	/** Range to find connections to the power grid, in centimeters */
	UPROPERTY(EditAnywhere, Category = "Power Adapter")
	float PowerGridConnectionRange{10000.0f};
};

UCLASS(NotBlueprintable)
class MODULARPOWERARMOR_API UMPAExternalPowerConnectionManager : public UMPAPowerArmorBehavior
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPAPowerAdapterBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void BeginPlay() override;
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::PreDefault; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay() override;
	// End UMPAPowerAdapterBehavior interface
protected:
	void RecalculatePowerConsumption(const TArray<UMPAPowerAdapterBehavior*>& PowerAdapters);
	void ChargeFromGridPowerConnection(const TArray<UMPAPowerAdapterBehavior*>& PowerAdapters, float DeltaTime);
	void UpdateCurrentPowerConnection(float ConnectionSearchRadius, float DeltaTime);
	
	/** Power info that this connection manager holds */
	UPROPERTY(Replicated, SaveGame)
	TObjectPtr<UFGPowerInfoComponent> LocalPowerInfo;

	/** Power connection belong to the connection manager */
	UPROPERTY(Replicated, SaveGame)
	TObjectPtr<UFGPowerConnectionComponent> LocalPowerConnection;
	
	/** Currently calculated maximum power consumption */
	UPROPERTY(SaveGame)
	float CurrentMaximumPowerConsumption{0.0f};
	
	/** Power connection that we are currently connected to */
	UPROPERTY(Replicated, SaveGame)
	TObjectPtr<UFGPowerConnectionComponent> ActivePowerConnection;
	
	/** Amount of grace time given when power connection is out of range */
	UPROPERTY(SaveGame)
	float PowerConnectionGraceTime{0.0f};
};
