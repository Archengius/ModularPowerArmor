// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "AudioEventsCache.h"
#include "MPABasicPowerSinkBehavior.h"
#include "MPAEnergyShieldBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPAEnergyShieldBehavior : public UMPABasicPowerSinkBehavior
{
	GENERATED_BODY()
public:
	UMPAEnergyShieldBehavior();

	// Begin UMPAPowerArmorBehavior interface
	virtual void BeginPlay() override;
	virtual int32 GetAdjustDamagePriority() const override { return MPAArmorBehaviorDamagePriorities::EnergyShield; }
	virtual float AdjustDamage(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser, const FDamageEvent* DamageEvent) override;
	// End UMPAPowerArmorBehavior interface

	// Begin UMPABasicPowerSinkBehavior interface
	virtual float ReceiveEnergy(float EnergyAmount) override;
	// End UMPABasicPowerSinkBehavior interface

	// Begin IMPAArmorPowerSinkInterface
	virtual int32 GetChargingPriority() const override { return MPAArmorPowerSinkChargingPriorities::EnergyShield; }
	// End IMPAArmorPowerSinkInterface
	
	/** Returns true if the energy shield is currently charged */
	bool IsEnergyShieldCharged() const;
protected:
	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayShieldDischargeEffects(const FVector& HitLocation);
	
	UFUNCTION(Client, Unreliable)
	void Client_PlayShieldUpEffects();

	/** Damage types that energy shields will not protect against */
	UPROPERTY(EditAnywhere, Category = "Energy Shield")
	TArray<TSubclassOf<UDamageType>> ShieldDamageTypeIgnoreList;

	/** Audio effect played when the shield has been triggered and negated some damage */
	UPROPERTY(EditAnywhere, Category = "Energy Shield")
	TSoftObjectPtr<UAkAudioEvent> ShieldDischargeSoundEffect;
	
	/** Audio effect played when the shield is back online after being fully recharged */
	UPROPERTY(EditAnywhere, Category = "Energy Shield")
	TSoftObjectPtr<UAkAudioEvent> ShieldUpSoundEffect;
};
