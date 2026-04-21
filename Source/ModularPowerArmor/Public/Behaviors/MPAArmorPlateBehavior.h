// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPAPowerArmorBehavior.h"
#include "MPAArmorPlateBehavior.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPAArmorPlateBehavior : public UMPAPowerArmorBehavior
{
	GENERATED_BODY()
public:
	// Begin UMPAArmorPlateBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	// End UMPAArmorPlateBehavior interface

	FORCEINLINE float GetDamageNegation() const { return DamageNegation; }
	FORCEINLINE float GetMaxDamageAbsorption() const { return MaxDamageAbsorption; }
	FORCEINLINE const TArray<TSubclassOf<UDamageType>>& GetDamageTypeIgnoreList() const { return ArmorPlateDamageTypeIgnoreList; }
protected:
	/** Amount of damage negated by a single armor plate behavior */
	UPROPERTY(EditAnywhere, Category = "Armor Plate")
	float DamageNegation{20.0f};

	/** Maximum fraction of damage that can be negated by the armor plates */
	UPROPERTY(EditAnywhere, Category = "Armor Plate")
	float MaxDamageAbsorption{0.5f};

	/** Damage types that these armor plates do not protect against */
	UPROPERTY(EditAnywhere, Category = "Armor Plate")
	TArray<TSubclassOf<UDamageType>> ArmorPlateDamageTypeIgnoreList;	
};

/** Dynamic behavior spawned by armor plates to handle their combined damage negation */
UCLASS(NotBlueprintable)
class MODULARPOWERARMOR_API UMPADynamicArmorPlateBehavior : public UMPAArmorPlateBehavior
{
	GENERATED_BODY()
public:
	// Begin UMPAArmorPlateBehavior interface
	virtual int32 GetAdjustDamagePriority() const override { return MPAArmorBehaviorDamagePriorities::ArmorPlate; }
	virtual float AdjustDamage(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser, const FDamageEvent* DamageEvent) override;
	// End UMPAArmorPlateBehavior interface
};
