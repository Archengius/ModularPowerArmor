// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "AudioEventsCache.h"
#include "FGDynamicStruct.h"
#include "FGInventoryComponent.h"
#include "FGSaveInterface.h"
#include "UObject/Object.h"
#include "MPAPowerArmorBehavior.generated.h"

class AController;
class UDamageType;
class AMPAModularPowerArmor;
struct FPowerArmorAggregateStats;

namespace MPAArmorBehaviorTickGroups
{
	static constexpr int32 First = -100;
	static constexpr int32 PreDefault = -10;
	static constexpr int32 Default = 0;
	static constexpr int32 PostDefault = 10;
	static constexpr int32 Last = 100;
}

namespace MPAArmorBehaviorDamagePriorities
{
	static constexpr int32 EnergyShield = 20;
	static constexpr int32 ArmorPlate = 10;
	static constexpr int32 Default = 0;
}

UCLASS(Abstract, Blueprintable, Within = MPAModularPowerArmor)
class MODULARPOWERARMOR_API UMPAPowerArmorBehavior : public UObject, public IFGSaveInterface
{
	GENERATED_BODY()
public:
	UMPAPowerArmorBehavior();

	// Begin UObject interface
	virtual UWorld* GetWorld() const override;
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual bool IsNameStableForNetworking() const override { return true; }
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;
	virtual bool CallRemoteFunction(UFunction* Function, void* Parms, FOutParmRec* OutParms, FFrame* Stack) override;
	// End UObject interface

	// Begin IFGSaveInterface
	virtual bool ShouldSave_Implementation() const override { return true; }
	// End IFGSaveInterface

	/** Allows returning additional refunds when the module is removed from the armor. Will be called on the CDO. */
	virtual void GetDismantleRefunds(const FFGDynamicStruct& TypeSpecificData, TArray<FInventoryStack>& OutInventoryStacks) const {}

	/** Called when the behavior is created and BeginPlay is dispatched on the actor. Can be called later in case of dynamically created armor behaviors and when replicating behaviors to clients */
	virtual void BeginPlay() {}
	/** Called when the behavior is removed or the owning power armor actor is destroyed */
	virtual void EndPlay();
	/** Called to determine the order in which behaviors must be ticked. Lower values are ticked first */
	virtual int32 GetTickOrder() const { return MPAArmorBehaviorTickGroups::Default; }
	/** Called every frame to update the behavior while the armor is equipped */
	virtual void Tick(float DeltaTime) {}

	/** Called when the power armor behavior is created on the server. Will only be called once. Keep in mind that Initialize is called in order of module creation, so do not try to find other behaviors here */
	virtual void Initialize(const FFGDynamicStruct& ItemState) {}
	/** Returns data of this armor behavior serialized to item state. Such data will persist across armor re-equips */
	FFGDynamicStruct SerializeToItemState() const;

	/** Returns the priority of this module relative to other modules for AdjustDamage order. Higher behaviors modules are applied first */
	virtual int32 GetAdjustDamagePriority() const { return MPAArmorBehaviorDamagePriorities::Default; }
	/** Called to adjust the damage received by the player taking armor into account */
	virtual float AdjustDamage(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser, const FDamageEvent* DamageEvent) { return DamageAmount; }

	/** Sets a guid for this armor behavior */
	void SetGridElementGuid(const FGuid& NewGridElementGuid);
	/** Returns the guid of the owning armor module in the armor grid if this behavior is created from an armor module */
	FORCEINLINE FGuid GetGridElementGuid() const { return GridElementGuid; }
protected:
	/** Called to allocate the new item state struct for PopulateItemState to write to */
	virtual FFGDynamicStruct AllocateNewItemState() const { return FFGDynamicStruct(); }
	/** Populates given item state struct with the serialized data */
	virtual void PopulateItemState(FFGDynamicStruct& ItemState) const {}
	
	/** Must be called when data saved to the item state has been dirtied */
	void MarkItemStateDirty();
	
	/** Guid of the grid element that created this behavior. Will not be set for dynamically created behaviors */
	UPROPERTY(SaveGame)
	FGuid GridElementGuid;

	/** Audio events cache used by the behavior to load audio events */
	FAudioEventsCache AudioEventsCache;
};
