// See LICENSE.txt for licensing information

#include "Buildables/MPABuildableArmorWorkstation.h"
#include "FGBuildingDescriptor.h"
#include "FGCentralStorageSubsystem.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryLibrary.h"
#include "FGItemCategory.h"
#include "FGPlayerState.h"
#include "FGRecipeManager.h"
#include "MPAArmorModuleDescriptor.h"
#include "MPABlueprintFunctionLibrary.h"
#include "MPAGameplaySettings.h"
#include "UnrealNetwork.h"

AMPABuildableArmorWorkstation::AMPABuildableArmorWorkstation()
{
	InputArmorInventoryComponent = CreateDefaultSubobject<UFGInventoryComponent>(TEXT("InputArmorInventory"));
	OutputArmorInventoryComponent = CreateDefaultSubobject<UFGInventoryComponent>(TEXT("OutputArmorInventory"));
	DisassemblyInventoryComponent = CreateDefaultSubobject<UFGInventoryComponent>(TEXT("DisassemblyInventory"));
}

void AMPABuildableArmorWorkstation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, bWorkstationHasActiveRecipe);
}

void AMPABuildableArmorWorkstation::GetConditionalReplicatedProps(TArray<FFGCondReplicatedProperty>& outProps) const
{
	Super::GetConditionalReplicatedProps(outProps);
	FG_DOREPCONDITIONAL(ThisClass, CurrentRecipeData);
	FG_DOREPCONDITIONAL(ThisClass, CurrentRecipeProgress);
	FG_DOREPCONDITIONAL_WITH_NOTIFY(ThisClass, CurrentArmorBlueprint, OnRep_CurrentArmorBlueprint);
	FG_DOREPCONDITIONAL(ThisClass, bHasSpaceInStorageInventory);
	FG_DOREPCONDITIONAL(ThisClass, bHasSpaceInArmorOutputInventory);
}

void AMPABuildableArmorWorkstation::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		InputArmorInventoryComponent->SetReplicationRelevancyOwner(this);
		InputArmorInventoryComponent->SetDefaultSize(1);
		InputArmorInventoryComponent->AddArbitrarySlotSize(0, 1);
		InputArmorInventoryComponent->mItemFilter.BindUObject(this, &AMPABuildableArmorWorkstation::IsItemAllowedInArmorInventory);
		InputArmorInventoryComponent->OnItemAddedDelegate.AddDynamic(this, &AMPABuildableArmorWorkstation::OnInputArmorItemAdded);
		InputArmorInventoryComponent->OnItemRemovedDelegate.AddDynamic(this, &AMPABuildableArmorWorkstation::OnInputArmorItemRemoved);

		OutputArmorInventoryComponent->SetReplicationRelevancyOwner(this);
		OutputArmorInventoryComponent->SetDefaultSize(1);
		OutputArmorInventoryComponent->AddArbitrarySlotSize(0, 1);
		OutputArmorInventoryComponent->mItemFilter.BindUObject(this, &AMPABuildableArmorWorkstation::IsItemAllowedInArmorInventory);
		OutputArmorInventoryComponent->OnSlotUpdatedDelegate.AddDynamic(this, &AMPABuildableArmorWorkstation::OnOutputArmorInventoryUpdated);

		DisassemblyInventoryComponent->SetReplicationRelevancyOwner(this);
		DisassemblyInventoryComponent->SetDefaultSize(DisassemblyDefaultInventorySize);
		DisassemblyInventoryComponent->OnSlotUpdatedDelegate.AddDynamic(this, &AMPABuildableArmorWorkstation::OnStorageInventoryUpdated);

		UpdateHasSpaceInStorageInventory();
		UpdateHasSpaceInArmorOutputInventory();
	}
}

bool AMPABuildableArmorWorkstation::IsItemAllowedInArmorInventory(const TSubclassOf<UObject> ItemType, int32)
{
	const TSubclassOf<UFGItemDescriptor> ItemDescriptorClass{ ItemType.Get() };
	return ItemDescriptorClass && UMPAArmorModuleDescriptor::GetPowerArmorGridSize(ItemDescriptorClass).Size() > 0;
}

void AMPABuildableArmorWorkstation::OnInputArmorItemAdded(TSubclassOf<UFGItemDescriptor>, int32, UFGInventoryComponent*)
{
	CurrentArmorBlueprint = FMPAWorkstationArmorBlueprint{};

	FInventoryStack ArmorInventoryStack;
	if (InputArmorInventoryComponent->GetStackFromIndex(0, ArmorInventoryStack) && ArmorInventoryStack.HasItems())
	{
		FMPAPowerArmorGridDescriptor ArmorGridDescriptor;
		if (UMPABlueprintFunctionLibrary::DecomposePowerArmorStateToGrid(ArmorInventoryStack, ArmorGridDescriptor))
		{
			CurrentArmorBlueprint.BlueprintGuid = FGuid::NewGuid();
			CurrentArmorBlueprint.GridDescriptor = ArmorGridDescriptor;
		}
	}
	mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentArmorBlueprint));
	OnRep_CurrentArmorBlueprint();
}

void AMPABuildableArmorWorkstation::OnInputArmorItemRemoved(TSubclassOf<UFGItemDescriptor>, int32, UFGInventoryComponent*)
{
	CurrentArmorBlueprint = FMPAWorkstationArmorBlueprint{};
	mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentArmorBlueprint));
	OnRep_CurrentArmorBlueprint();
}

void AMPABuildableArmorWorkstation::OnStorageInventoryUpdated(int32)
{
	UpdateHasSpaceInStorageInventory();
}

void AMPABuildableArmorWorkstation::OnOutputArmorInventoryUpdated(int32)
{
	UpdateHasSpaceInArmorOutputInventory();
}

void AMPABuildableArmorWorkstation::OnRep_CurrentArmorBlueprint()
{
	fgcheck(IsInGameThread());
	OnArmorBlueprintChanged.Broadcast();
}

void AMPABuildableArmorWorkstation::UpdateHasSpaceInStorageInventory()
{
	if (HasAuthority())
	{
		bHasSpaceInStorageInventory = !bWorkstationHasActiveRecipe || DisassemblyInventoryComponent->HasEnoughSpaceForStacks(CurrentRecipeData.ArmorDismantleRefunds);
		mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, bHasSpaceInStorageInventory));
	}
}

void AMPABuildableArmorWorkstation::UpdateHasSpaceInArmorOutputInventory()
{
	if (HasAuthority())
	{
		bHasSpaceInArmorOutputInventory = OutputArmorInventoryComponent->IsIndexEmpty(0);
		mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, bHasSpaceInArmorOutputInventory));
	}
}

bool AMPABuildableArmorWorkstation::CanProduce_Implementation() const
{
	return Super::CanProduce_Implementation() && HasPower() && HasActiveRecipe() && GetCurrentRecipeErrorStatus() == EWorkstationRecipeErrorStatus::None;
}

float AMPABuildableArmorWorkstation::GetProductionProgress() const
{
	return CurrentRecipeProgress;
}

float AMPABuildableArmorWorkstation::GetDefaultProductionCycleTime() const
{
	return CurrentRecipeData.TotalModificationTime / ArmorAssemblySpeed;
}

float AMPABuildableArmorWorkstation::GetProductionCycleTime() const
{
	return CurrentRecipeData.TotalModificationTime / ArmorAssemblySpeed / GetCurrentPotential();
}

void AMPABuildableArmorWorkstation::GetDismantleRefund_Implementation(TArray<FInventoryStack>& OutDismantleRefund, const bool bNoBuildCostEnabled) const
{
	Super::GetDismantleRefund_Implementation(OutDismantleRefund, bNoBuildCostEnabled);

	if (bWorkstationHasActiveRecipe)
	{
		if (CurrentRecipeData.InputArmorStack.HasItems())
		{
			OutDismantleRefund.Add(CurrentRecipeData.InputArmorStack);
		}

		for (const FItemAmount& PowerArmorCost : CurrentRecipeData.TotalArmorRecipeCost)
		{
			OutDismantleRefund.Add(FInventoryStack(PowerArmorCost.Amount, PowerArmorCost.ItemClass));
		}
		UFGInventoryLibrary::ConsolidateInventoryItems(OutDismantleRefund);
	}
}

void AMPABuildableArmorWorkstation::Dismantle_Implementation()
{
	Super::Dismantle_Implementation();

	bWorkstationHasActiveRecipe = false;
	CurrentRecipeProgress = 0.0f;
	CurrentRecipeData = FMPAPowerArmorModificationData{};
}

void AMPABuildableArmorWorkstation::Factory_TickProducing(const float DeltaTime)
{
	Super::Factory_TickProducing(DeltaTime);

	if (bWorkstationHasActiveRecipe)
	{
		const float ProductionCycleTime = FMath::Max(GetProductionCycleTime(), 0.1f);
		CurrentRecipeProgress += DeltaTime / ProductionCycleTime;

		if (CurrentRecipeProgress >= 1.0f)
		{
			Factory_CompleteCurrentRecipe();
			
			bWorkstationHasActiveRecipe = false;
			CurrentRecipeProgress = 0.0f;
			CurrentRecipeData = FMPAPowerArmorModificationData{};
			UpdateHasSpaceInStorageInventory();

			mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentRecipeProgress));
			mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentRecipeData));

			Factory_ProductionCycleCompleted(CurrentRecipeProgress - 1.0f);
		}
	}
}

TSubclassOf<UFGItemDescriptor> AMPABuildableArmorWorkstation::GetRecipeProducerItemDescriptor_Implementation(UObject* WorldContext) const
{
	if (GetClass() == StaticClass())
	{
		// If this is a reference to the "wildcard" armor workstation, point to the wildcard item descriptor
		return GetDefault<UMPAGameplaySettings>()->WildcardArmorWorkstationItemDescriptor.LoadSynchronous();
	}
	if (const AFGRecipeManager* RecipeManager = AFGRecipeManager::Get(WorldContext))
	{
		// Otherwise, look it up as a buildable through recipe manager
		return RecipeManager->FindBuildingDescriptorByClass(GetClass());
	}
	return nullptr;
}

void AMPABuildableArmorWorkstation::Factory_CompleteCurrentRecipe()
{
	if (CurrentRecipeData.ResultArmorStack.HasItems())
	{
		OutputArmorInventoryComponent->AddStack(CurrentRecipeData.ResultArmorStack);
	}
	DisassemblyInventoryComponent->AddStacks(CurrentRecipeData.ArmorDismantleRefunds);
}

EWorkstationRecipeErrorStatus AMPABuildableArmorWorkstation::GetCurrentRecipeErrorStatus() const
{
	if (!HasPower())
	{
		return EWorkstationRecipeErrorStatus::NoPower;
	}
	if (!bHasSpaceInArmorOutputInventory)
	{
		return EWorkstationRecipeErrorStatus::ArmorOutputInventoryFull;
	}
	if (!bHasSpaceInStorageInventory)
	{
		return EWorkstationRecipeErrorStatus::StorageInventoryFull;
	}
	return EWorkstationRecipeErrorStatus::None;
}

EWorkstationCheckModificationResult AMPABuildableArmorWorkstation::CheckModification(const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, AFGCharacterPlayer* PlayerCharacter, FMPAPowerArmorModificationData& OutModificationData) const
{
	FInventoryStack InputInventoryStack;
	InputArmorInventoryComponent->GetStackFromIndex(0, InputInventoryStack);

	// If we cannot calculate the modification data, there is no valid armor in the input slot
	const bool bNoCostEnabled = PlayerCharacter != nullptr && PlayerCharacter->GetInventory()->GetNoBuildCost();
	bool bHasAnyArmorGridChanges = false;
	if (!UMPABlueprintFunctionLibrary::CalculatePowerArmorModificationData(InputInventoryStack, NewPowerArmorGrid, bNoCostEnabled, OutModificationData, bHasAnyArmorGridChanges))
	{
		return EWorkstationCheckModificationResult::InvalidModification;
	}

	// Return early if there are no changes detected
	if (!bHasAnyArmorGridChanges)
	{
		return EWorkstationCheckModificationResult::NothingChanged;
	}

	// Check the complexity before we check anything else since this feedback is important to be given early
	if (OutModificationData.TotalBuildComplexity > MaxArmorComplexity)
	{
		return EWorkstationCheckModificationResult::ComplexityTooHigh;
	}

	// Check whenever we can afford this modification now
	if (!CheckCanAffordModification(PlayerCharacter, OutModificationData.TotalArmorRecipeCost))
	{
		return EWorkstationCheckModificationResult::CannotAfford;
	}

	// Check output space now in both the output inventory and the disassembly inventory
	if (!OutputArmorInventoryComponent->HasEnoughSpaceForStack(OutModificationData.ResultArmorStack))
	{
		return EWorkstationCheckModificationResult::OutputSlotFull;
	}
	if (!DisassemblyInventoryComponent->HasEnoughSpaceForStacks(OutModificationData.ArmorDismantleRefunds))
	{
		return EWorkstationCheckModificationResult::DismantleRefundsFull;
	}

	// Check for power and whenever we have an active recipe
	if (!HasPower())
	{
		return EWorkstationCheckModificationResult::NoPower;
	}
	if (HasActiveRecipe())
	{
		return EWorkstationCheckModificationResult::WorkstationBusy;
	}
	return EWorkstationCheckModificationResult::Success;
}

void AMPABuildableArmorWorkstation::SetArmorBlueprint(const FMPAWorkstationArmorBlueprint& NewArmorBlueprint)
{
	if (HasAuthority())
	{
		if (CurrentArmorBlueprint.BlueprintGuid.IsValid() && CurrentArmorBlueprint.BlueprintGuid == NewArmorBlueprint.BlueprintGuid &&
			CurrentArmorBlueprint.GridDescriptor.GridSize == NewArmorBlueprint.GridDescriptor.GridSize)
		{
			UMPABlueprintFunctionLibrary::SanitizeArmorGridDescriptor(NewArmorBlueprint.GridDescriptor, CurrentArmorBlueprint.GridDescriptor);
			mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentArmorBlueprint));
			OnRep_CurrentArmorBlueprint();
		}
	}
}

void AMPABuildableArmorWorkstation::StartModification(const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, AFGCharacterPlayer* PlayerCharacter)
{
	if (HasAuthority())
	{
		FMPAPowerArmorModificationData SuggestedModificationData;
		if (CheckModification(NewPowerArmorGrid, PlayerCharacter, SuggestedModificationData) == EWorkstationCheckModificationResult::Success)
		{
			if (SuggestedModificationData.InputArmorStack.HasItems())
			{
				InputArmorInventoryComponent->RemoveFromIndex(0, SuggestedModificationData.InputArmorStack.NumItems);
			}
			ConsumeModificationCost(PlayerCharacter, SuggestedModificationData.TotalArmorRecipeCost);

			bWorkstationHasActiveRecipe = true;
			CurrentRecipeProgress = 0.0f;
			CurrentRecipeData = SuggestedModificationData;
			UpdateHasSpaceInStorageInventory();

			mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentRecipeProgress));
			mPropertyReplicator.MarkPropertyDirty(GET_MEMBER_NAME_CHECKED(ThisClass, CurrentRecipeData));
		}
	}
}

void AMPABuildableArmorWorkstation::GetAllAvailableRecipes(TArray<FMPAWorkstationModuleCategory>& OutAvailableRecipes)
{
	OutAvailableRecipes.Reset();

	TMap<TSubclassOf<UFGItemCategory>, TArray<TSubclassOf<UFGRecipe>>> RecipesByCategory;

	TArray<TSubclassOf<UFGRecipe>> AllAvailableRecipes;
	if (AFGRecipeManager* RecipeManager = AFGRecipeManager::Get(this))
	{
		RecipeManager->GetAvailableRecipesForProducer(GetClass(), AllAvailableRecipes);
	}

	for (const TSubclassOf<UFGRecipe>& AvailableRecipe : AllAvailableRecipes)
	{
		if (const TSubclassOf<UFGItemCategory> RecipeCategory = UFGRecipe::GetCategory(AvailableRecipe))
		{
			RecipesByCategory.FindOrAdd(RecipeCategory).Add(AvailableRecipe);	
		}
	}

	TArray<TSubclassOf<UFGItemCategory>> SortedRecipeCategories;
	RecipesByCategory.GenerateKeyArray(SortedRecipeCategories);

	SortedRecipeCategories.StableSort([](const TSubclassOf<UFGItemCategory>& A, const TSubclassOf<UFGItemCategory>& B)
	{
		return A.GetDefaultObject()->GetMenuPriorityFromInstance() < B.GetDefaultObject()->GetMenuPriorityFromInstance();
	});

	for (const TSubclassOf<UFGItemCategory>& RecipeCategory : SortedRecipeCategories)
	{
		TArray<TSubclassOf<UFGRecipe>> SortedRecipes = MoveTemp(RecipesByCategory.FindChecked(RecipeCategory));

		SortedRecipes.StableSort([](const TSubclassOf<UFGRecipe>& A, const TSubclassOf<UFGRecipe>& B)
		{
			return UFGRecipe::GetManufacturingMenuPriority(A) < UFGRecipe::GetManufacturingMenuPriority(B);
		});

		FMPAWorkstationModuleCategory ModuleCategory;
		ModuleCategory.ModuleCategory = RecipeCategory;
		ModuleCategory.Recipes = MoveTemp(SortedRecipes);

		OutAvailableRecipes.Add(ModuleCategory);
	}
}

FMPAAvailableModificationCost AMPABuildableArmorWorkstation::CalculateAvailableModificationCost(const AFGCharacterPlayer* PlayerCharacter, TSubclassOf<UFGItemDescriptor> ItemDescriptor) const
{
	FMPAAvailableModificationCost ResultModificationCost;
	ResultModificationCost.InventoryItemAmount += DisassemblyInventoryComponent->GetNumItems(ItemDescriptor);

	if (PlayerCharacter != nullptr)
	{
		ResultModificationCost.InventoryItemAmount += PlayerCharacter->GetInventory()->GetNumItems(ItemDescriptor);
		if (AFGCentralStorageSubsystem* CentralStorageSubsystem = AFGCentralStorageSubsystem::Get(GetWorld()))
		{
			ResultModificationCost.CentralStorageItemAmount += CentralStorageSubsystem->GetNumItemsFromCentralStorage(ItemDescriptor);
		}
	}

	ResultModificationCost.TotalItemAmount = ResultModificationCost.InventoryItemAmount + ResultModificationCost.CentralStorageItemAmount;
	return ResultModificationCost;
}

bool AMPABuildableArmorWorkstation::CheckCanAffordModification(const AFGCharacterPlayer* PlayerCharacter, const TArray<FItemAmount>& ModificationCost) const
{
	for (const FItemAmount& ItemAmount : ModificationCost)
	{
		if (ItemAmount.ItemClass && ItemAmount.Amount > 0)
		{
			const int32 AvailableItemAmount = CalculateAvailableModificationCost(PlayerCharacter, ItemAmount.ItemClass).TotalItemAmount;
			if (AvailableItemAmount < ItemAmount.Amount)
			{
				return false;
			}
		}
	}
	return true;
}

static void ConsumeCostFromInventoryComponent(TArray<FItemAmount>& WriteableModificationCost, UFGInventoryComponent* InventoryComponent)
{
	for (int32 Index = WriteableModificationCost.Num() - 1; Index >= 0; Index--)
	{
		FItemAmount& ItemAmount = WriteableModificationCost[Index];
		const int32 TotalItemAmount = InventoryComponent->GetNumItems(ItemAmount.ItemClass);
		const int32 ItemAmountRemoved = FMath::Min(ItemAmount.Amount, TotalItemAmount);

		if (ItemAmountRemoved > 0)
		{
			InventoryComponent->Remove(ItemAmount.ItemClass, ItemAmountRemoved);
		}

		ItemAmount.Amount -= ItemAmountRemoved;
		if (ItemAmount.Amount <= 0)
		{
			WriteableModificationCost.RemoveAtSwap(Index);
		}
	}
}

static void ConsumeCostFromCentralStorage(TArray<FItemAmount>& WriteableModificationCost, AFGCentralStorageSubsystem* CentralStorageSubsystem)
{
	for (int32 Index = WriteableModificationCost.Num() - 1; Index >= 0; Index--)
	{
		FItemAmount& ItemAmount = WriteableModificationCost[Index];
		const int32 TotalItemAmount = CentralStorageSubsystem->GetNumItemsFromCentralStorage(ItemAmount.ItemClass);
		const int32 ItemAmountRemoved = FMath::Min(ItemAmount.Amount, TotalItemAmount);

		if (ItemAmountRemoved > 0)
		{
			CentralStorageSubsystem->TryRemoveItemsFromCentralStorage(ItemAmount.ItemClass, ItemAmountRemoved);
		}
		
		ItemAmount.Amount -= ItemAmountRemoved;
		if (ItemAmount.Amount <= 0)
		{
			WriteableModificationCost.RemoveAtSwap(Index);
		}
	}
}

void AMPABuildableArmorWorkstation::ConsumeModificationCost(AFGCharacterPlayer* PlayerCharacter, const TArray<FItemAmount>& ModificationCost)
{
	TArray<FItemAmount> WriteableModificationCost = ModificationCost;

	ConsumeCostFromInventoryComponent(WriteableModificationCost, DisassemblyInventoryComponent);
	if (PlayerCharacter != nullptr)
	{
		bool bTakeFromInventoryBeforeCentralStorage = false;
		if(const AFGPlayerState* PlayerState = PlayerCharacter->GetPlayerState<AFGPlayerState>())
		{
			bTakeFromInventoryBeforeCentralStorage = PlayerState->GetTakeFromInventoryBeforeCentralStorage();
		}
		
		if (bTakeFromInventoryBeforeCentralStorage)
		{
			ConsumeCostFromInventoryComponent(WriteableModificationCost, PlayerCharacter->GetInventory());

			if (AFGCentralStorageSubsystem* CentralStorageSubsystem = AFGCentralStorageSubsystem::Get(GetWorld()))
			{
				ConsumeCostFromCentralStorage(WriteableModificationCost, CentralStorageSubsystem);
			}
		}
		else
		{
			if (AFGCentralStorageSubsystem* CentralStorageSubsystem = AFGCentralStorageSubsystem::Get(GetWorld()))
			{
				ConsumeCostFromCentralStorage(WriteableModificationCost, CentralStorageSubsystem);
			}
			
			ConsumeCostFromInventoryComponent(WriteableModificationCost, PlayerCharacter->GetInventory());
		}
	}
}
