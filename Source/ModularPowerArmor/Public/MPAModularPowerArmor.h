// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "FGSuitBase.h"
#include "GameplayTagContainer.h"
#include "MPAPowerArmorItemState.h"
#include "Equipment/FGEquipment.h"
#include "MPAModularPowerArmor.generated.h"

class AFGPlayerController;
class UCharacterMovementComponent;
class UMPAPowerArmorBehavior;

struct FMPADynamicAttributeModifier
{
	FName AttributeModifierName;
	float AddedValue{0.0f};
	
	FMPADynamicAttributeModifier() = default;
	FMPADynamicAttributeModifier(const FName AttributeModifierName, const float AddedValue) : AttributeModifierName(AttributeModifierName), AddedValue(AddedValue) {}
};

UCLASS(Blueprintable)
class MODULARPOWERARMOR_API AMPAModularPowerArmor : public AFGSuitBase
{
	GENERATED_BODY()
public:
	AMPAModularPowerArmor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin AActor interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// End AActor interface
	
	// Begin IFGSaveInterface
	virtual void PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
	// End IFGSaveInterface

	// Begin AFGEquipment interface
	virtual void LoadFromItemState_Implementation(const FFGDynamicStruct& ItemState) override;
	virtual FFGDynamicStruct SaveToItemState_Implementation() const override;
	virtual float AdjustDamage_Implementation(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser) override;
	// End AFGEquipment interface
	
	/** Returns the character owning this equipment */
	AFGCharacterPlayer* GetOwnerCharacter() const;
	/** Returns the player controller owning this equipment */
	AFGPlayerController* GetOwnerPlayerController() const;

	/** Returns all armor behaviors currently active on the armor */
	UFUNCTION(BlueprintPure, Category = "Modular Power Armor")
	const TArray<UMPAPowerArmorBehavior*>& GetArmorBehaviors() const { return ObjectPtrDecay(ArmorBehaviors); }

	/** Returns the instance of the armor behavior by class, or nullptr if there is none */
	UFUNCTION(BlueprintPure, Category = "Modular Power Armor", meta = (DeterminesOutputType = "ArmorBehaviorClass"))
	UMPAPowerArmorBehavior* FindArmorBehaviorByClass(TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass) const;
	
	/** Returns the instance of the armor behavior by class, or nullptr if there is none */
	template<typename T> 
	T* FindArmorBehaviorByClass() const
	{
		return Cast<T>(FindArmorBehaviorByClass(T::StaticClass()));
	}

	/** 
	 * Creates a new dynamic armor behavior and adds it to the list of armor behaviors. 
	 * Dynamic armor behaviors will not persist across armor re-equips and do not originate from grid modules 
	 */
	UMPAPowerArmorBehavior* CreateDynamicArmorBehavior(TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass);

	/** Attempts to find an existing dynamic armor behavior by class, or creates a new one otherwise */
	UMPAPowerArmorBehavior* FindOrCreateDynamicArmorBehavior(TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass);

	/** Attempts to find an existing dynamic armor behavior by class, or creates a new one otherwise */
	template<typename T>
	T* FindOrCreateDynamicArmorBehavior()
	{
		return Cast<T>(FindOrCreateDynamicArmorBehavior(T::StaticClass()));
	}

	/** Creates a dynamic behavior of the given type if it does not exist yet. If you need access to the created behavior, use FindOrCreateDynamicArmorBehavior */
	template<typename T>
	void RequireDynamicDependencyBehavior()
	{
		FindOrCreateDynamicArmorBehavior(T::StaticClass());
	}

	/** Returns the value of the attribute with currently active attribute modifiers applied */
	UFUNCTION(BlueprintPure, Category = "Modular Power Armor")
	float GetCurrentAttributeValue(const FGameplayTag& Attribute) const;

	/** Functions called to add or remove attribute modifiers */
	void AddOrUpdateAttributeModifier(const FGameplayTag& Attribute, const FMPADynamicAttributeModifier& AttributeModifier);
	void RemoveAttributeModifier(const FGameplayTag& Attribute, FName AttributeModifiedName);

	/** Called when item state of the behavior changes */
	void NotifyBehaviorItemStateChanged(UMPAPowerArmorBehavior* PowerArmorBehavior);

	/** Returns equipped modular power armor for character */
	static AMPAModularPowerArmor* GetModularPowerArmor(const AFGCharacterPlayer* PlayerCharacter);
	
	/** Called once to bind global delegates to handle power armor attributes */
	static void BindGlobalDelegates();

	FORCEINLINE FIntPoint GetArmorGridSize() const { return ArmorGridSize; }
protected:
	// Server-side only functions, client will not call these
	void DestroyArmorBehaviors();
	void InitializeArmorBehaviors();
	void ProcessDirtyArmorBehaviors();

	UFUNCTION()
	void OnRep_ArmorBehaviors();

	/** Size of the armor grid for this power armor */
	UPROPERTY(EditDefaultsOnly, Category = "Modular Power Armor")
	FIntPoint ArmorGridSize{ForceInit};

	/** Armor grid contents for this power armor equipment */
	UPROPERTY(SaveGame)
	FMPAPowerArmorItemState PowerArmorGrid;

	/** Armor behaviors. Created on the server, replicated and support RPCs */
	UPROPERTY(ReplicatedUsing = OnRep_ArmorBehaviors, SaveGame)
	TArray<TObjectPtr<UMPAPowerArmorBehavior>> ArmorBehaviors;

	UPROPERTY()
	TArray<TWeakObjectPtr<UMPAPowerArmorBehavior>> ClientArmorBehaviors;

	/** Attribute modifiers applied to the attribute values by the installed modules. Simulated locally */
	TMap<FGameplayTag, TArray<FMPADynamicAttributeModifier>> ArmorAttributes;

	UPROPERTY(SaveGame)
	TArray<TObjectPtr<UMPAPowerArmorBehavior>> DirtyArmorBehaviors;
	
	/** Used to avoid duplicate BeginPlay calls when Initialize creates new dynamic behaviors */
	bool bIsBulkDispatchingBeginPlay{false};
};
