// See LICENSE.txt for licensing information

#include "Behaviors/MPASolarPanelBehavior.h"
#include "FGCharacterPlayer.h"
#include "FGTimeSubsystem.h"
#include "MPAModularPowerArmor.h"

void UMPASolarPanelBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	
	GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPAPlayerSkyDetectionBehavior>();
}

void UMPASolarPanelBehavior::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	const AFGTimeOfDaySubsystem* TimeOfDaySubsystem = AFGTimeOfDaySubsystem::Get(this);
	const UMPAPlayerSkyDetectionBehavior* SkyDetectionBehavior = GetOuterAMPAModularPowerArmor()->FindArmorBehaviorByClass<UMPAPlayerSkyDetectionBehavior>();

	if (TimeOfDaySubsystem != nullptr && !TimeOfDaySubsystem->IsNight() && SkyDetectionBehavior != nullptr && SkyDetectionBehavior->CanSeeSky())
	{
		const float PowerGenerationMultiplier = 1.0f + FMath::Pow(TimeOfDaySubsystem->GetDayPct(), 2.0f);
		const float CurrentPowerGeneration = MaximumPowerGeneration * PowerGenerationMultiplier * DeltaTime;
		
		const float EnergyDelta = FMath::Min(CurrentPowerGeneration, FMath::Max(EnergyCapacity - EnergyStored, 0.0f));
		if (EnergyDelta > 0.0f)
		{
			EnergyStored += EnergyDelta;
			MarkItemStateDirty();
		}
	}
}

void UMPAPlayerSkyDetectionBehavior::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	bCanPlayerSeeSky = false;
	if (const AFGCharacterPlayer* OwnerPlayerCharacter = GetOuterAMPAModularPowerArmor()->GetOwnerCharacter())
	{
		const FVector PlayerLocation = OwnerPlayerCharacter->GetActorLocation();
		const FVector TraceEndLocation = PlayerLocation + FVector::UpVector * 10000.0f;

		FCollisionQueryParams CollisionQueryParams;
		CollisionQueryParams.AddIgnoredActor(OwnerPlayerCharacter);

		FHitResult HitResult;
		bCanPlayerSeeSky = !GetWorld()->SweepSingleByChannel(HitResult, PlayerLocation, TraceEndLocation, FQuat::Identity, 
			ECC_Visibility, FCollisionShape::MakeSphere(10.0f), CollisionQueryParams);
	}
}
