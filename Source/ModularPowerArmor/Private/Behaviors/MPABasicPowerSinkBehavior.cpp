// See LICENSE.txt for licensing information

#include "Behaviors/MPABasicPowerSinkBehavior.h"
#include "UnrealNetwork.h"

void UMPABasicPowerSinkBehavior::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, EnergyStored);
}

void UMPABasicPowerSinkBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);

	if (const FMPABasicPowerBehaviorState* BehaviorState = ItemState.GetValuePtr<FMPABasicPowerBehaviorState>())
	{
		EnergyStored = FMath::Clamp(BehaviorState->EnergyStored, 0.0f, EnergyCapacity);
	}
	CreatePowerSystem();
}

FFGDynamicStruct UMPABasicPowerSinkBehavior::AllocateNewItemState() const
{
	return FFGDynamicStruct{ FMPABasicPowerBehaviorState{} };
}

void UMPABasicPowerSinkBehavior::PopulateItemState(FFGDynamicStruct& ItemState) const
{
	Super::PopulateItemState(ItemState);
	
	if (FMPABasicPowerBehaviorState* BehaviorState = ItemState.GetValuePtr<FMPABasicPowerBehaviorState>())
	{
		BehaviorState->EnergyStored = EnergyStored;
	}
}

float UMPABasicPowerSinkBehavior::ReceiveEnergy(const float EnergyAmount)
{
	const float MaxReceivedEnergy = FMath::Max( EnergyCapacity - EnergyStored, 0.0f );
	const float EnergyReceived = FMath::Min(EnergyAmount, MaxReceivedEnergy);
	
	if (EnergyReceived > 0.0f)
	{
		EnergyStored += EnergyReceived;
		MarkItemStateDirty();
		return EnergyReceived;
	}
	return 0.0f;
}

bool UMPABasicPowerSinkBehavior::ConsumeEnergy(const float EnergyAmount)
{
	if (EnergyStored >= EnergyAmount)
	{
		EnergyStored -= EnergyAmount;
		MarkItemStateDirty();
		return true;
	}
	return false;
}

float UMPABasicPowerSinkBehavior::GetEnergyStored() const
{
	return FMath::Min(EnergyStored, EnergyCapacity);
}

float UMPABasicPowerSinkBehavior::GetMaxEnergyCapacity() const
{
	return FMath::Max(EnergyCapacity, 0.0f);
}

void UMPABasicPowerSourceBehavior::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, EnergyStored);
}

void UMPABasicPowerSourceBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	
	if (const FMPABasicPowerBehaviorState* BehaviorState = ItemState.GetValuePtr<FMPABasicPowerBehaviorState>())
	{
		EnergyStored = FMath::Clamp(BehaviorState->EnergyStored, 0.0f, EnergyCapacity);
	}

	CreatePowerSystem();
}

FFGDynamicStruct UMPABasicPowerSourceBehavior::AllocateNewItemState() const
{
	return FFGDynamicStruct{ FMPABasicPowerBehaviorState{} };
}

void UMPABasicPowerSourceBehavior::PopulateItemState(FFGDynamicStruct& ItemState) const
{
	Super::PopulateItemState(ItemState);
	
	if (FMPABasicPowerBehaviorState* BehaviorState = ItemState.GetValuePtr<FMPABasicPowerBehaviorState>())
	{
		BehaviorState->EnergyStored = EnergyStored;
	}
}

float UMPABasicPowerSourceBehavior::GetMaxExtractedEnergy() const
{
	return EnergyStored;
}

bool UMPABasicPowerSourceBehavior::ExtractEnergy(const float EnergyAmount)
{
	if (EnergyStored >= EnergyAmount)
	{
		EnergyStored -= EnergyAmount;
		MarkItemStateDirty();
		return true;
	}
	return false;
}
