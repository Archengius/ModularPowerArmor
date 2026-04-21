// See LICENSE.txt for licensing information

#include "Behaviors/MPABeltImmunityBehavior.h"
#include "MPAGameplayTags.h"
#include "MPAModularPowerArmor.h"
#include "UnrealNetwork.h"

void UMPABeltImmunityBehavior::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, bIsImmuneToConveyorBelts);
}

void UMPABeltImmunityBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	bIsImmuneToConveyorBelts = EnergyStored >= PowerConsumption;
}

void UMPABeltImmunityBehavior::BeginPlay()
{
	Super::BeginPlay();
	AddOrUpdateAttributeModifiers();
}

void UMPABeltImmunityBehavior::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (GetOuterAMPAModularPowerArmor()->HasAuthority())
	{
		bIsImmuneToConveyorBelts = ConsumeEnergy(PowerConsumption * DeltaTime);
	}

	AddOrUpdateAttributeModifiers();
}

void UMPABeltImmunityBehavior::EndPlay()
{
	Super::EndPlay();
	
	GetOuterAMPAModularPowerArmor()->RemoveAttributeModifier(MPAGameplayTags::Attributes::ConveyorBeltImmunity, GetFName());
}

void UMPABeltImmunityBehavior::AddOrUpdateAttributeModifiers()
{
	const FMPADynamicAttributeModifier AttributeModifier{GetFName(), bIsImmuneToConveyorBelts ? 1.0f : 0.0f};
	GetOuterAMPAModularPowerArmor()->AddOrUpdateAttributeModifier(MPAGameplayTags::Attributes::ConveyorBeltImmunity, AttributeModifier);
}
