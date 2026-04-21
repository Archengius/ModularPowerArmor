// See LICENSE.txt for licensing information

#include "Behaviors/MPAArmorPlateBehavior.h"
#include "MPAModularPowerArmor.h"

void UMPAArmorPlateBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);

	GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPADynamicArmorPlateBehavior>();
}

float UMPADynamicArmorPlateBehavior::AdjustDamage(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser, const FDamageEvent* DamageEvent)
{
	float TotalDamageNegation{0.0f};
	float TotalMaxDamageAbsorption{0.0f};
	int32 NumArmorPlates{0};
	

	for (const UMPAPowerArmorBehavior* PowerArmorBehavior : GetOuterAMPAModularPowerArmor()->GetArmorBehaviors())
	{
		if (const UMPAArmorPlateBehavior* ArmorPlateBehavior = Cast<UMPAArmorPlateBehavior>(PowerArmorBehavior))
		{
			if (DamageType != nullptr && !ArmorPlateBehavior->GetDamageTypeIgnoreList().Contains(DamageType->GetClass()))
			{
				TotalDamageNegation += ArmorPlateBehavior->GetDamageNegation();
				TotalMaxDamageAbsorption += ArmorPlateBehavior->GetMaxDamageAbsorption();
				NumArmorPlates++;
			}
		}
	}
	
	if (NumArmorPlates > 0 && TotalDamageNegation > 0.0f && TotalMaxDamageAbsorption > 0.0f)
	{
		TotalMaxDamageAbsorption /= NumArmorPlates;
		const float DamageNegated = FMath::Min(FMath::Min(DamageAmount, TotalDamageNegation), DamageAmount * TotalMaxDamageAbsorption);
		return FMath::Max(DamageAmount - DamageNegated, 0.0f);
	}
	return DamageAmount;
}
