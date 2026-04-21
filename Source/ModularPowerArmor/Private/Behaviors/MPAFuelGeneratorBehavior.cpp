// See LICENSE.txt for licensing information

#include "Behaviors/MPAFuelGeneratorBehavior.h"
#include "FGBuildableGeneratorFuel.h"
#include "FGCentralStorageSubsystem.h"
#include "FGGameState.h"
#include "FGItemDescriptorNuclearFuel.h"
#include "FGItemPickup_Spawnable.h"
#include "MPAModularPowerArmor.h"
#include "UnrealNetwork.h"

void UMPAFuelGeneratorBehavior::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, CurrentFuelDescriptor);
	DOREPLIFETIME(ThisClass, CurrentFuelAmount);
	DOREPLIFETIME(ThisClass, InitialFuelAmount);
}

void UMPAFuelGeneratorBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	
	if (const FMPAFuelGeneratorBehaviorItemState* BehaviorItemState = ItemState.GetValuePtr<FMPAFuelGeneratorBehaviorItemState>())
	{
		CurrentFuelDescriptor = BehaviorItemState->CurrentFuelDescriptor;
		CurrentFuelAmount = BehaviorItemState->CurrentFuelAmount;
		InitialFuelAmount = BehaviorItemState->InitialFuelAmount;
	}
}

void UMPAFuelGeneratorBehavior::BeginPlay()
{
	Super::BeginPlay();

	if (GetOuterAMPAModularPowerArmor()->HasAuthority())
	{
		if (bPopulateFuelTypesFromGenerator)
		{
			CacheGeneratorFuelTypes();
		}
	}
}

void UMPAFuelGeneratorBehavior::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetOuterAMPAModularPowerArmor()->HasAuthority())
	{
		if (!LiquidFuelTypes.IsEmpty() && !bInitializedFluidContainerTypes)
		{
			CacheLiquidFuelTypeContainers();
		}
		
		if (EnergyCapacity > EnergyStored && DeltaTime > 0.0f)
		{
			if (CurrentFuelAmount <= 0.0f || CurrentFuelDescriptor == nullptr)
			{
				TryLoadNewFuel();
			}
			if (CurrentFuelAmount > 0.0f && CurrentFuelDescriptor != nullptr)
			{
				BurnFuel(DeltaTime);
			}
		}
	}
}

FFGDynamicStruct UMPAFuelGeneratorBehavior::AllocateNewItemState() const
{
	return FFGDynamicStruct{ FMPAFuelGeneratorBehaviorItemState{} };
}

void UMPAFuelGeneratorBehavior::PopulateItemState(FFGDynamicStruct& ItemState) const
{
	Super::PopulateItemState(ItemState);
	
	if (FMPAFuelGeneratorBehaviorItemState* BehaviorItemState = ItemState.GetValuePtr<FMPAFuelGeneratorBehaviorItemState>())
	{
		BehaviorItemState->CurrentFuelDescriptor = CurrentFuelDescriptor;
		BehaviorItemState->CurrentFuelAmount = CurrentFuelAmount;
		BehaviorItemState->InitialFuelAmount = InitialFuelAmount;
	}
}

void UMPAFuelGeneratorBehavior::CacheGeneratorFuelTypes()
{
	SolidFuelTypes.Empty();
	LiquidFuelTypes.Empty();
	bInitializedFluidContainerTypes = false;
	FluidContainerTypes.Empty();

	if (const AFGBuildableGeneratorFuel* GeneratorType = FuelGeneratorClass.GetDefaultObject())
	{
		for (const TSoftClassPtr<UFGItemDescriptor>& SoftFuelTypeClass : GeneratorType->GetDefaultFuelClasses())
		{
			if (const TSubclassOf<UFGItemDescriptor> FuelTypeDescriptor = SoftFuelTypeClass.LoadSynchronous())
			{
				const EResourceForm ResourceForm = UFGItemDescriptor::GetForm(FuelTypeDescriptor);
				if (ResourceForm == EResourceForm::RF_SOLID)
				{
					SolidFuelTypes.Add(FuelTypeDescriptor);
				}
				else if (ResourceForm == EResourceForm::RF_GAS || ResourceForm == EResourceForm::RF_LIQUID)
				{
					LiquidFuelTypes.Add(FuelTypeDescriptor);
				}
			}
		}
	}
}

void UMPAFuelGeneratorBehavior::CacheLiquidFuelTypeContainers()
{
	if (const UFluidPackagingRegistry* FluidPackagingRegistry = GetWorld()->GetSubsystem<UFluidPackagingRegistry>())
	{
		FluidContainerTypes.Empty();
		bInitializedFluidContainerTypes = true;

		for (const FFluidContainerInfo& FluidContainerInfo : FluidPackagingRegistry->GetAllUnpackagingRecipes())
		{
			if (LiquidFuelTypes.Contains(FluidContainerInfo.FluidAmount.ItemClass))
			{
				FluidContainerTypes.Add(FluidContainerInfo.FilledContainer, FluidContainerInfo);
			}
		}
	}
}

void UMPAFuelGeneratorBehavior::TryLoadNewFuel()
{
	InitialFuelAmount = 0;
	CurrentFuelAmount = 0.0f;
	CurrentFuelDescriptor = nullptr;

	const AFGCharacterPlayer* OwnerCharacter = GetOuterAMPAModularPowerArmor()->GetOwnerCharacter();
	AFGCentralStorageSubsystem* CentralStorageSubsystem = AFGCentralStorageSubsystem::Get(GetWorld());
	if (OwnerCharacter == nullptr || CentralStorageSubsystem == nullptr)
	{
		return;
	}

	TSet<TSubclassOf<UFGItemDescriptor>> PotentialFuelDescriptors;

	// Iterate over player inventory and central storage to find all fuel descriptors that are available to be used
	UFGInventoryComponent* PlayerInventory = OwnerCharacter->GetInventory();
	for (int32 SlotIndex = 0; SlotIndex < PlayerInventory->GetSizeLinear(); SlotIndex++)
	{
		FInventoryStack InventoryStack;
		if (PlayerInventory->GetStackFromIndex(SlotIndex, InventoryStack) && InventoryStack.HasItems())
		{
			if (SolidFuelTypes.Contains(InventoryStack.Item.GetItemClass()) || FluidContainerTypes.Contains(InventoryStack.Item.GetItemClass()))
			{
				PotentialFuelDescriptors.Add(InventoryStack.Item.GetItemClass());
			}
		}
	}

	TArray<FItemAmount> AllCentralStorageItems;
	CentralStorageSubsystem->GetAllItemsFromCentralStorage(AllCentralStorageItems);
	for (const FItemAmount& ItemAmount : AllCentralStorageItems)
	{
		if (SolidFuelTypes.Contains(ItemAmount.ItemClass) || FluidContainerTypes.Contains(ItemAmount.ItemClass))
		{
			PotentialFuelDescriptors.Add(ItemAmount.ItemClass);
		}
	}

	// Sort by combined energy value to find the most efficient fuel for us to consume
	TArray<TSubclassOf<UFGItemDescriptor>> SortedItemDescriptors = PotentialFuelDescriptors.Array();
	SortedItemDescriptors.StableSort([&](const TSubclassOf<UFGItemDescriptor>& A, const TSubclassOf<UFGItemDescriptor>& B)
	{
		const FFluidContainerInfo* FluidContainerInfoA = FluidContainerTypes.Find(A);
		const FFluidContainerInfo* FluidContainerInfoB = FluidContainerTypes.Find(B);

		const float FuelEnergyA = FluidContainerInfoA ? FluidContainerInfoA->FluidAmount.Amount * UFGItemDescriptor::GetEnergyValue(
			FluidContainerInfoA->FluidAmount.ItemClass) : UFGItemDescriptor::GetEnergyValue(A);
		const float FuelEnergyB = FluidContainerInfoB ? FluidContainerInfoB->FluidAmount.Amount * UFGItemDescriptor::GetEnergyValue(
			FluidContainerInfoB->FluidAmount.ItemClass) : UFGItemDescriptor::GetEnergyValue(B);

		return FuelEnergyA > FuelEnergyB;
	});

	if (!SortedItemDescriptors.IsEmpty())
	{
		// We have a fuel descriptor, consume it from the inventory or central storage, depending on the preferences
		const TSubclassOf<UFGItemDescriptor> NewFuelItemDescriptor = SortedItemDescriptors[0];
		constexpr int32 ExpectedFuelItemBurnAmount = 1;
		int32 ResultFuelItemsConsumed = 0;

		bool bTakeFromInventoryBeforeCentralStorage = false;
		if(const AFGPlayerState* PlayerState = OwnerCharacter->GetPlayerState<AFGPlayerState>())
		{
			bTakeFromInventoryBeforeCentralStorage = PlayerState->GetTakeFromInventoryBeforeCentralStorage();
		}
		
		if (bTakeFromInventoryBeforeCentralStorage)
		{
			ResultFuelItemsConsumed = FMath::Min(ExpectedFuelItemBurnAmount, PlayerInventory->GetNumItems(NewFuelItemDescriptor));
			if (ResultFuelItemsConsumed > 0)
			{
				PlayerInventory->Remove(NewFuelItemDescriptor, ResultFuelItemsConsumed);
			}
			else
			{
				ResultFuelItemsConsumed = CentralStorageSubsystem->TryRemoveItemsFromCentralStorage(NewFuelItemDescriptor, ExpectedFuelItemBurnAmount);
			}
		}
		else
		{
			ResultFuelItemsConsumed = CentralStorageSubsystem->TryRemoveItemsFromCentralStorage(NewFuelItemDescriptor, ExpectedFuelItemBurnAmount);
			if (ResultFuelItemsConsumed == 0)
			{
				ResultFuelItemsConsumed = FMath::Min(ExpectedFuelItemBurnAmount, PlayerInventory->GetNumItems(NewFuelItemDescriptor));
				PlayerInventory->Remove(NewFuelItemDescriptor, ResultFuelItemsConsumed);
			}
		}

		if (ResultFuelItemsConsumed > 0)
		{
			if (const FFluidContainerInfo* FluidContainerInfo = FluidContainerTypes.Find(NewFuelItemDescriptor))
			{
				// This is a liquid fuel, so the actual fuel is the fluid contained in the container, not the container itself
				CurrentFuelDescriptor = FluidContainerInfo->FluidAmount.ItemClass;
				InitialFuelAmount = FluidContainerInfo->FluidAmount.Amount * ResultFuelItemsConsumed;
				CurrentFuelAmount = InitialFuelAmount;
			}
			else
			{
				// This is a solid fuel, so the item consumed is the fuel type
				CurrentFuelDescriptor = NewFuelItemDescriptor;
				InitialFuelAmount = ResultFuelItemsConsumed;
				CurrentFuelAmount = InitialFuelAmount;
			}
		}
	}
}

void UMPAFuelGeneratorBehavior::BurnFuel(const float DeltaTime)
{
	const float FuelEnergyAmount = UFGItemDescriptor::GetEnergyValue(CurrentFuelDescriptor);

	const float MaxLoadedFuelEnergy = FMath::Max(FuelEnergyAmount * CurrentFuelAmount, 0.0f);
	const float MaxEnergyStorageCapacity = FMath::Max(EnergyCapacity - EnergyStored, 0.0f);

	const float MaxPowerProduction = FMath::Min(MaxLoadedFuelEnergy, MaxEnergyStorageCapacity);
	const float CurrentPowerProduction = FMath::Min(PowerProduction * DeltaTime, MaxPowerProduction);

	if (CurrentPowerProduction > 0.0f)
	{
		const float FuelAmountConsumed = CurrentPowerProduction / FuelEnergyAmount;
		CurrentFuelAmount -= FuelAmountConsumed;
		EnergyStored += CurrentPowerProduction;

		if (CurrentFuelAmount <= 0.0f)
		{
			if (const TSubclassOf<UFGItemDescriptorNuclearFuel> NuclearFuelDescriptor = CurrentFuelDescriptor.Get())
			{
				const TSubclassOf<UFGItemDescriptor> NuclearWasteDescriptor = UFGItemDescriptorNuclearFuel::GetSpentFuelClass(NuclearFuelDescriptor);
				const int32 NuclearWasteAmount = UFGItemDescriptorNuclearFuel::GetAmountWasteCreated(NuclearFuelDescriptor) * InitialFuelAmount;
				if (NuclearWasteDescriptor && NuclearWasteAmount > 0)
				{
					const FInventoryStack NuclearWasteItemStack{NuclearWasteAmount, NuclearFuelDescriptor};
					const AFGCharacterPlayer* OwnerCharacter = GetOuterAMPAModularPowerArmor()->GetOwnerCharacter();
					if (OwnerCharacter && OwnerCharacter->GetInventory()->HasEnoughSpaceForStack(NuclearWasteItemStack))
					{
						OwnerCharacter->GetInventory()->AddStack(NuclearWasteItemStack);
					}
					else
					{
						AFGItemPickup_Spawnable::CreateItemDrop(OwnerCharacter->GetInventory(), NuclearWasteItemStack, OwnerCharacter->GetActorLocation(), FRotator::ZeroRotator);
					}
				}
			}

			CurrentFuelAmount = 0.0f;
			CurrentFuelDescriptor = nullptr;
			InitialFuelAmount = 0;
		}
		MarkItemStateDirty();
	}
}
