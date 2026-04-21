// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "FGRecipeProducerInterface.h"
#include "MPAPowerArmorItemState.h"
#include "Buildables/FGBuildableFactory.h"
#include "MPABuildableArmorWorkstation.generated.h"

UENUM(BlueprintType)
enum class EWorkstationCheckModificationResult : uint8
{
	Success,
	WorkstationBusy,
	NoPower,
	InvalidModification,
	CannotAfford,
	DismantleRefundsFull,
	OutputSlotFull,
	ComplexityTooHigh,
	NothingChanged,
};

UENUM(BlueprintType)
enum class EWorkstationRecipeErrorStatus : uint8
{
	None,
	NoPower,
	ArmorOutputInventoryFull,
	StorageInventoryFull,
};

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAWorkstationModuleCategory
{
	GENERATED_BODY()

	/** Category of all the recipes in this category */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation Module Category")
	TSubclassOf<UFGItemCategory> ModuleCategory;

	/** All recipes in this category, sorted by priority */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation Module Category")
	TArray<TSubclassOf<UFGRecipe>> Recipes;
};

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAAvailableModificationCost
{
	GENERATED_BODY()

	/** Available item amount in player and armor workstation inventory */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Available Modification Cost")
	int32 InventoryItemAmount{0};

	/** Available item amount in the central storage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Available Modification Cost")
	int32 CentralStorageItemAmount{0};

	/** Total amount of items available */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Available Modification Cost")
	int32 TotalItemAmount{0};
};

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAWorkstationArmorBlueprint
{
	GENERATED_BODY()

	/** ID of this blueprint. Updated every time blueprint source item (e.g. input armor changes). Invalid when no armor is inserted */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	FGuid BlueprintGuid;

	/** Armor grid descriptor for this blueprint */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	FMPAPowerArmorGridDescriptor GridDescriptor;
};

UCLASS()
class MODULARPOWERARMOR_API AMPABuildableArmorWorkstation : public AFGBuildableFactory, public IFGRecipeProducerInterface
{
	GENERATED_BODY()
public:
	AMPABuildableArmorWorkstation();

	// Begin UObject interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	// End UObject interface

	// Begin AActor interface
	virtual void BeginPlay() override;
	// End AActor interface

	// Begin IFGConditionalReplicationInterface
	virtual void GetConditionalReplicatedProps(TArray<FFGCondReplicatedProperty>& outProps) const override;
	// End IFGConditionalReplicationInterface

	// Begin IFGDismantleInterface
	virtual void GetDismantleRefund_Implementation(TArray<FInventoryStack>& OutDismantleRefund, bool bNoBuildCostEnabled) const override;
	virtual void Dismantle_Implementation() override;
	// End IFGDismantleInterface

	// Begin AFGBuildableFactory interface
	virtual bool CanProduce_Implementation() const override;
	virtual float GetProductionProgress() const override;
	virtual float GetDefaultProductionCycleTime() const override;
	virtual float GetProductionCycleTime() const override;
	virtual void Factory_TickProducing(float DeltaTime) override;
	// End AFGBuildableFactory interface

	// Begin IFGRecipeProducerInterface
	virtual TSubclassOf<UFGItemDescriptor> GetRecipeProducerItemDescriptor_Implementation(UObject* WorldContext) const override;
	// End IFGRecipeProducerInterface

	/** Returns the inventory component of the workstation, with a single slot for the power armor */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE UFGInventoryComponent* GetInputArmorInventory() const { return InputArmorInventoryComponent; }

	/** Returns the inventory component of the workstation, with a single slot for the power armor */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE UFGInventoryComponent* GetOutputArmorInventory() const { return OutputArmorInventoryComponent; }

	/** Returns the inventory used for storage of disassembly refunds and assembly cost */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE UFGInventoryComponent* GetStorageInventory() const { return DisassemblyInventoryComponent; }

	/** Returns maximum complexity of the armor assembled in the workstation */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE int32 GetMaxArmorComplexity() const { return MaxArmorComplexity; }

	/** Returns size of the armor blueprint grid that this workstation has */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE FIntPoint GetBlueprintGridSize() const { return BlueprintGridSize; }
	
	/** Returns true if the workstation is currently processing a recipe */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE bool HasActiveRecipe() const { return bWorkstationHasActiveRecipe; }

	/** Returns the error code for the currently running recipe */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	EWorkstationRecipeErrorStatus GetCurrentRecipeErrorStatus() const;
	
	/** Returns the progress of the current operation */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FORCEINLINE float GetCurrentRecipeProgress() const { return CurrentRecipeProgress; }

	/** Calculates whenever the given modification can be performed using this workstation and the resources available */
	UFUNCTION(BlueprintCallable, Category = "Armor Workstation", BlueprintPure = false)
	EWorkstationCheckModificationResult CheckModification(const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, AFGCharacterPlayer* PlayerCharacter, FMPAPowerArmorModificationData& OutModificationData) const;

	/** Calculates how many items are available for paying off the armor modification cost */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	FMPAAvailableModificationCost CalculateAvailableModificationCost(const AFGCharacterPlayer* PlayerCharacter, TSubclassOf<UFGItemDescriptor> ItemDescriptor) const;

	/** Returns the current armor blueprint in the workstation */
	UFUNCTION(BlueprintPure, Category = "Armor Workstation")
	const FMPAWorkstationArmorBlueprint& GetCurrentArmorBlueprint() const { return CurrentArmorBlueprint; }

	/** Populates a list of all currently available module recipes */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Armor Workstation")
	void GetAllAvailableRecipes(TArray<FMPAWorkstationModuleCategory>& OutAvailableRecipes);

	/** Updates the armor blueprint currently contained in the workstation */
	UFUNCTION(BlueprintAuthorityOnly, BlueprintCallable, Category = "Armor Workstation")
	void SetArmorBlueprint(const FMPAWorkstationArmorBlueprint& NewArmorBlueprint);

	/** Starts a modification process. Must be called on the server */
	UFUNCTION(BlueprintAuthorityOnly, BlueprintCallable, Category = "Armor Workstation")
	void StartModification(const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, AFGCharacterPlayer* PlayerCharacter);

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnArmorGridBlueprintChangedDelegate); 

	/** Triggered on the client and the server when the current armor blueprint changes */
	UPROPERTY(BlueprintAssignable, Category = "Armor Workstation")
	FOnArmorGridBlueprintChangedDelegate OnArmorBlueprintChanged;
protected:
	bool IsItemAllowedInArmorInventory(TSubclassOf<UObject> ItemType, int32 ItemAmount);
	UFUNCTION()
	void OnInputArmorItemAdded(TSubclassOf<UFGItemDescriptor> ItemType, int32 ItemAmount, UFGInventoryComponent* FromInventoryComponent);
	UFUNCTION()
	void OnInputArmorItemRemoved(TSubclassOf<UFGItemDescriptor> ItemType, int32 ItemAmount, UFGInventoryComponent* FromInventoryComponent);
	UFUNCTION()
	void OnStorageInventoryUpdated(int32 SlotIndex);
	UFUNCTION()
	void OnOutputArmorInventoryUpdated(int32 SlotIndex);

	void UpdateHasSpaceInStorageInventory();
	void UpdateHasSpaceInArmorOutputInventory();
	
	bool CheckCanAffordModification(const AFGCharacterPlayer* PlayerCharacter, const TArray<FItemAmount>& ModificationCost) const;
	void ConsumeModificationCost(AFGCharacterPlayer* PlayerCharacter, const TArray<FItemAmount>& ModificationCost);

	UFUNCTION()
	void OnRep_CurrentArmorBlueprint();
	
	/** Called to award rewards for the currently processing recipe */
	virtual void Factory_CompleteCurrentRecipe();
	
	UPROPERTY()
	TObjectPtr<UFGInventoryComponent> InputArmorInventoryComponent;

	UPROPERTY()
	TObjectPtr<UFGInventoryComponent> OutputArmorInventoryComponent;

	UPROPERTY()
	TObjectPtr<UFGInventoryComponent> DisassemblyInventoryComponent;

	/** Speed of the assembly process for this workstation */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Workstation")
	float ArmorAssemblySpeed{1.0f};

	/** Maximum complexity of the armor that can be assembled by this workstation */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Workstation")
	int32 MaxArmorComplexity{100};

	/** Size of the armor blueprint grid. This is the maximum size of the grid that the workstation will be able to edit */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Workstation")
	FIntPoint BlueprintGridSize{ForceInit};

	/** Maximum size of the disassembly inventory */
	UPROPERTY(EditDefaultsOnly, Category = "Armor Workstation")
	int32 DisassemblyDefaultInventorySize{32};

	/** Armor grid blueprint for the current armor item. Reset when the armor is removed from the input slot */
	UPROPERTY(SaveGame, meta = (FGReplicatedUsing = OnRep_CurrentArmorBlueprint))
	FMPAWorkstationArmorBlueprint CurrentArmorBlueprint;

	/** True if the workstation has an active recipe */
	UPROPERTY(SaveGame, Replicated)
	bool bWorkstationHasActiveRecipe{false};

	/** True if there is space in storage inventory */
	UPROPERTY(meta = (FGReplicated))
	bool bHasSpaceInStorageInventory{false};

	/** True if there is space in armor output inventory */
	UPROPERTY(meta = (FGReplicated))
	bool bHasSpaceInArmorOutputInventory{false};

	/** Data for the recipe currently processed by the workstation */
	UPROPERTY(SaveGame, meta = (FGReplicated))
	FMPAPowerArmorModificationData CurrentRecipeData;

	/** Current normalized progress of the recipe */
	UPROPERTY(SaveGame, meta = (FGReplicated))
	float CurrentRecipeProgress{0.0f};
};
