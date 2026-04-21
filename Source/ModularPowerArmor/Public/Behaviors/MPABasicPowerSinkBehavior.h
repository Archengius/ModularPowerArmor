// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPAPowerArmorBehavior.h"
#include "MPAArmorPowerSystem.h"
#include "MPABasicPowerSinkBehavior.generated.h"

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPABasicPowerBehaviorState
{
	GENERATED_BODY()

	/** Amount of energy stored in this power sink */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Sink")
	float EnergyStored{0.0f};
};

UCLASS(Abstract)
class MODULARPOWERARMOR_API UMPABasicPowerSinkBehavior : public UMPAPowerArmorBehavior, public IMPAArmorPowerSinkInterface
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPAPowerArmorBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::PostDefault; }
	// End UMPAPowerArmorBehavior interface
	
	// Begin IMPAArmorPowerSinkInterface interface
	virtual float ReceiveEnergy(float EnergyAmount) override;
	virtual float GetEnergyStored() const override;
	virtual float GetMaxEnergyCapacity() const override;
	// End IMPAArmorPowerSinkInterface interface
protected:
	// Begin UMPAPowerArmorBehavior interface
	virtual FFGDynamicStruct AllocateNewItemState() const override;
	virtual void PopulateItemState(FFGDynamicStruct& ItemState) const override;
	// End UMPAPowerArmorBehavior interface
	
	/** Utility function to consume the given energy amount from the power sink */
	bool ConsumeEnergy(float EnergyAmount);

	/** Energy capacity for this power sink. This is the maximum amount of energy stored */
	UPROPERTY(EditAnywhere, Category = "Power Sink")
	float EnergyCapacity{1000.0f};
	
	/** Amount of energy currently stored in the power sink */
	UPROPERTY(SaveGame, Replicated)
	float EnergyStored{0.0};
};

UCLASS(Abstract)
class MODULARPOWERARMOR_API UMPABasicPowerSourceBehavior : public UMPAPowerArmorBehavior, public IMPAArmorPowerSourceInterface
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPAPowerArmorBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::PreDefault; }
	// End UMPAPowerArmorBehavior interface
	
	// Begin IMPAArmorPowerSinkInterface interface
	virtual float GetMaxExtractedEnergy() const override;
	virtual bool ExtractEnergy(float EnergyAmount) override;
	// End IMPAArmorPowerSinkInterface interface
protected:
	// Begin UMPAPowerArmorBehavior interface
	virtual FFGDynamicStruct AllocateNewItemState() const override;
	virtual void PopulateItemState(FFGDynamicStruct& ItemState) const override;
	// End UMPAPowerArmorBehavior interface
	
	/** Energy capacity for this power source. This is the maximum amount of energy stored */
	UPROPERTY(EditAnywhere, Category = "Power Sink")
	float EnergyCapacity{1000.0f};
	
	/** Amount of energy currently stored in the power sink */
	UPROPERTY(SaveGame, Replicated)
	float EnergyStored{0.0};
};
