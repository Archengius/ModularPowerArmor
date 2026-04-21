// See LICENSE.txt for licensing information

#include "Behaviors/MPAEnergyShieldBehavior.h"
#include "AkGameplayStatics.h"
#include "FGCharacterPlayer.h"
#include "MPAModularPowerArmor.h"
#include "Engine/DamageEvents.h"

UMPAEnergyShieldBehavior::UMPAEnergyShieldBehavior()
{
	EnergyCapacity = 1000.0f;
}

void UMPAEnergyShieldBehavior::BeginPlay()
{
	Super::BeginPlay();
	
	AudioEventsCache.ResetSoftReferences();
	AudioEventsCache.AddSoftAudioEvent( ShieldDischargeSoundEffect );
	AudioEventsCache.AddSoftAudioEvent( ShieldUpSoundEffect );
	AudioEventsCache.CacheAudioEvents();
}

float UMPAEnergyShieldBehavior::AdjustDamage(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser, const FDamageEvent* DamageEvent)
{
	const AFGCharacterPlayer* InstigatorCharacter = GetOuterAMPAModularPowerArmor()->GetOwner<AFGCharacterPlayer>();
	if (IsEnergyShieldCharged() && InstigatorCharacter != nullptr && DamageType != nullptr && !ShieldDamageTypeIgnoreList.Contains(DamageType->GetClass()))
	{
		FVector ShieldHitLocation = InstigatorCharacter->GetActorLocation();
		if (DamageEvent != nullptr && DamageEvent->IsOfType(FPointDamageEvent::ClassID))
		{
			const FPointDamageEvent* PointDamageEvent = static_cast<const FPointDamageEvent*>(DamageEvent);
			ShieldHitLocation = PointDamageEvent->HitInfo.ImpactPoint;
		}

		NetMulticast_PlayShieldDischargeEffects(ShieldHitLocation);
		EnergyStored = 0.0f;
		MarkItemStateDirty();
		return 0.0f;
	}
	return DamageAmount;
}

float UMPAEnergyShieldBehavior::ReceiveEnergy(const float EnergyAmount)
{
	const float EnergyReceived = Super::ReceiveEnergy(EnergyAmount);
	if (EnergyReceived > 0.0f && IsEnergyShieldCharged())
	{
		Client_PlayShieldUpEffects();
	}
	return EnergyReceived;
}

bool UMPAEnergyShieldBehavior::IsEnergyShieldCharged() const
{
	return EnergyStored >= EnergyCapacity;
}

void UMPAEnergyShieldBehavior::NetMulticast_PlayShieldDischargeEffects_Implementation(const FVector& HitLocation)
{
	const AFGCharacterPlayer* InstigatorCharacter = GetOuterAMPAModularPowerArmor()->GetOwner<AFGCharacterPlayer>();
	if (UAkAudioEvent* ShieldDischargeEvent = ShieldDischargeSoundEffect.Get(); ShieldDischargeEvent != nullptr && InstigatorCharacter != nullptr)
	{
		UAkGameplayStatics::PostAkEventAtLocation(GetWorld(), ShieldDischargeEvent, HitLocation, FRotator::ZeroRotator);
	}
}

void UMPAEnergyShieldBehavior::Client_PlayShieldUpEffects_Implementation()
{
	const AFGCharacterPlayer* InstigatorCharacter = GetOuterAMPAModularPowerArmor()->GetOwner<AFGCharacterPlayer>();
	if (UAkAudioEvent* ShieldUpEvent = ShieldUpSoundEffect.Get(); ShieldUpEvent != nullptr && InstigatorCharacter != nullptr)
	{
		UAkGameplayStatics::PostAkEventAtLocation(GetWorld(), ShieldUpEvent, InstigatorCharacter->GetPawnViewLocation(), FRotator::ZeroRotator);
	}
}
