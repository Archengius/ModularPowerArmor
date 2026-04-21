// See LICENSE.txt for licensing information

#include "Behaviors/MPAExoskeletonBehavior.h"
#include "FGCharacterPlayer.h"
#include "MPAGameplayTags.h"
#include "MPAModularPowerArmor.h"
#include "UnrealNetwork.h"

void UMPAExoskeletonBehavior::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, CurrentEfficiency);
}

void UMPAExoskeletonBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	CurrentEfficiency = EnergyStored >= PowerConsumption ? 1.0f : 0.0f;
}

void UMPAExoskeletonBehavior::BeginPlay()
{
	Super::BeginPlay();
	
	// Update attribute modifiers before we tick
	AddOrUpdateAttributeModifiers();
}

PRAGMA_DISABLE_OPTIMIZATION

void UMPAExoskeletonBehavior::Tick(const float DeltaTime)
{
	Super::Tick( DeltaTime );
	
	if (GetOuterAMPAModularPowerArmor()->HasAuthority())
	{
		const AFGCharacterPlayer* OwnerPlayer = GetOuterAMPAModularPowerArmor()->GetOwner<AFGCharacterPlayer>();
		if (OwnerPlayer != nullptr && OwnerPlayer->IsPossessed())
		{
			const UFGCharacterMovementComponent* CharacterMovementComponent = OwnerPlayer->GetFGMovementComponent();
			const bool bShouldApplyInMovementMode = CharacterMovementComponent->MovementMode == MOVE_Walking || CharacterMovementComponent->MovementMode == MOVE_Falling;
			const bool bIsMovingLaterally = CharacterMovementComponent->Velocity.Size2D() >= 10.0f;
			if (bShouldApplyInMovementMode && bIsMovingLaterally)
			{
				const float PowerConsumptionMultiplier = CharacterMovementComponent->GetIsSprinting() ? SprintPowerConsumptionFactor : 1.0f;
				const float ResultPowerConsumption = PowerConsumption * PowerConsumptionMultiplier * DeltaTime;
				const float PowerConsumed = FMath::Min(EnergyStored, ResultPowerConsumption);
				
				if (PowerConsumed > 0.0f)
				{
					EnergyStored -= PowerConsumed;
					MarkItemStateDirty();
				}
				const float EfficiencyThisTick = PowerConsumed / ResultPowerConsumption;

				// Interpolate efficiency to avoid sharp changes in it and give it some time to replicate to the client
				CurrentEfficiency = FMath::FInterpConstantTo(CurrentEfficiency, EfficiencyThisTick, DeltaTime, 1.0f);
			}
		}
	}

	AddOrUpdateAttributeModifiers();
}

PRAGMA_ENABLE_OPTIMIZATION

void UMPAExoskeletonBehavior::AddOrUpdateAttributeModifiers()
{
	AMPAModularPowerArmor* ModularPowerArmor = GetOuterAMPAModularPowerArmor();

	// Update attributes currently set on the power suit. We do this on client as well since attribute values are not synced
	ModularPowerArmor->AddOrUpdateAttributeModifier(MPAGameplayTags::Attributes::WalkMovementSpeed, 
		FMPADynamicAttributeModifier(GetFName(), MovementSpeedBoost * CurrentEfficiency));
	ModularPowerArmor->AddOrUpdateAttributeModifier(MPAGameplayTags::Attributes::JumpHeight, 
	FMPADynamicAttributeModifier(GetFName(), JumpHeightBoost * CurrentEfficiency));
}

void UMPAExoskeletonBehavior::EndPlay()
{
	Super::EndPlay();
	
	AMPAModularPowerArmor* ModularPowerArmor = GetOuterAMPAModularPowerArmor();

	ModularPowerArmor->RemoveAttributeModifier(MPAGameplayTags::Attributes::WalkMovementSpeed, GetFName());
	ModularPowerArmor->RemoveAttributeModifier(MPAGameplayTags::Attributes::JumpHeight, GetFName());
}

