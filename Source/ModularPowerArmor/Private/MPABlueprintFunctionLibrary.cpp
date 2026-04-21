// See LICENSE.txt for licensing information

#include "MPABlueprintFunctionLibrary.h"
#include "MPAPowerArmorItemState.h"
#include "FGInventoryLibrary.h"
#include "FGItemCategory.h"
#include "FGPlayerState.h"
#include "FGRecipe.h"
#include "MPAArmorModuleDescriptor.h"
#include "MPAPowerArmorBehavior.h"

bool UMPABlueprintFunctionLibrary::IsRectWithinGridBounds(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntRect& Rect)
{
	const FIntRect GridBoundingBox(FIntPoint(), PowerArmorGrid.GridSize);
	return Rect.Area() > 0 && GridBoundingBox.Contains(Rect.Min) && GridBoundingBox.Contains(FIntPoint(Rect.Max.X - 1, Rect.Max.Y - 1));
}

TSubclassOf<UMPAArmorModuleDescriptor> UMPABlueprintFunctionLibrary::GetModuleDescriptorFromRecipe(const TSubclassOf<UFGRecipe> Recipe)
{
	if (Recipe)
	{
		if (const TArray<FItemAmount> RecipeProducts = UFGRecipe::GetProducts(Recipe); RecipeProducts.Num() == 1)
		{
			return TSubclassOf<UMPAArmorModuleDescriptor>( RecipeProducts[0].ItemClass.Get() );
		}
	}
	return nullptr;
}

bool UMPABlueprintFunctionLibrary::FindModuleByGuid(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FGuid& ElementGuid, FMPAPowerArmorElementDescriptor& OutElement, int32& OutElementIndex)
{
	for ( int32 ElementIndex = 0; ElementIndex < PowerArmorGrid.Elements.Num(); ElementIndex++ )
	{
		const FMPAPowerArmorElementDescriptor& GridElement = PowerArmorGrid.Elements[ElementIndex];
		if (GridElement.ElementGuid.IsValid() && GridElement.ElementGuid == ElementGuid)
		{
			OutElementIndex = ElementIndex;
			OutElement = GridElement;
			return true;
		}
	}
	OutElementIndex = INDEX_NONE;
	return false;
}

bool UMPABlueprintFunctionLibrary::FindModuleAtPosition(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, FMPAPowerArmorElementDescriptor& OutElement, int32& OutElementIndex)
{
	for ( int32 ElementIndex = 0; ElementIndex < PowerArmorGrid.Elements.Num(); ElementIndex++ )
	{
		const FMPAPowerArmorElementDescriptor& GridElement = PowerArmorGrid.Elements[ElementIndex];
		const FIntRect ModuleBoundingBox(GridElement.Position, GridElement.Position + UMPAArmorModuleDescriptor::GetModuleSize(GridElement.Type));
		if (ModuleBoundingBox.Area() > 0 && ModuleBoundingBox.Contains(Position))
		{
			OutElementIndex = ElementIndex;
			OutElement = GridElement;
			return true;
		}
	}
	OutElementIndex = INDEX_NONE;
	return false;
}

bool UMPABlueprintFunctionLibrary::CanPlaceModuleAt(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, TSubclassOf<UMPAArmorModuleDescriptor> Type, const FIntPoint& Position, TArray<FGuid>& OutOverlappingElementIds)
{
	OutOverlappingElementIds.Reset();
	const FIntRect ModuleBoundingBox(Position, Position + UMPAArmorModuleDescriptor::GetModuleSize(Type));

	if (!IsRectWithinGridBounds(PowerArmorGrid, ModuleBoundingBox))
	{
		return false;
	}
	
	for (const FMPAPowerArmorElementDescriptor& GridElement : PowerArmorGrid.Elements)
	{
		const FIntRect OtherModuleBoundingBox(GridElement.Position, GridElement.Position + UMPAArmorModuleDescriptor::GetModuleSize(GridElement.Type));
		if (OtherModuleBoundingBox.Area() > 0 && OtherModuleBoundingBox.Intersect(ModuleBoundingBox))
		{
			OutOverlappingElementIds.Add(GridElement.ElementGuid);
		}
	}
	return OutOverlappingElementIds.IsEmpty();
}

bool UMPABlueprintFunctionLibrary::CanMoveModuleTo(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FGuid& ElementGuid, const FIntPoint& NewPosition, TArray<FGuid>& OutOverlappingElementIds)
{
	OutOverlappingElementIds.Reset();

	FMPAPowerArmorElementDescriptor Element;
	int32 CurrentElementIndex{};
	if (!FindModuleByGuid(PowerArmorGrid, ElementGuid, Element, CurrentElementIndex))
	{
		return false;
	}

	const FIntRect ModuleBoundingBox(NewPosition, NewPosition + UMPAArmorModuleDescriptor::GetModuleSize(Element.Type));
	if (!IsRectWithinGridBounds(PowerArmorGrid, ModuleBoundingBox))
	{
		return false;
	}

	for (const FMPAPowerArmorElementDescriptor& GridElement : PowerArmorGrid.Elements)
	{
		if (GridElement.Position != Element.Position)
		{
			const FIntRect OtherModuleBoundingBox(GridElement.Position, GridElement.Position + UMPAArmorModuleDescriptor::GetModuleSize(GridElement.Type));
			if (OtherModuleBoundingBox.Area() > 0 && OtherModuleBoundingBox.Intersect(ModuleBoundingBox))
			{
				OutOverlappingElementIds.Add(GridElement.ElementGuid);
			}
		}
	}
	return OutOverlappingElementIds.IsEmpty();
}

bool UMPABlueprintFunctionLibrary::RemoveModuleAtPosition(FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, FMPAPowerArmorElementDescriptor& OutRemovedElement)
{
	FMPAPowerArmorElementDescriptor ElementToRemove;
	int32 ElementIndex{};
	if (FindModuleAtPosition(PowerArmorGrid, Position, ElementToRemove, ElementIndex))
	{
		OutRemovedElement = ElementToRemove;
		PowerArmorGrid.Elements.RemoveAt(ElementIndex);
		return true;
	}
	return false;
}

bool UMPABlueprintFunctionLibrary::PlaceModuleAtPosition(FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, TSubclassOf<UFGRecipe> Recipe, FMPAPowerArmorElementDescriptor& OutPlacedElement)
{
	const TSubclassOf<UMPAArmorModuleDescriptor> ElementType = GetModuleDescriptorFromRecipe(Recipe);
	TArray<FGuid> OverlappingElementGuids;
	if (ElementType != nullptr && CanPlaceModuleAt(PowerArmorGrid, ElementType, Position, OverlappingElementGuids))
	{
		FMPAPowerArmorElementDescriptor NewGridElement;
		NewGridElement.ElementGuid = FGuid::NewGuid();
		NewGridElement.Position = Position;
		NewGridElement.Type = ElementType;
		NewGridElement.Recipe = Recipe;

		OutPlacedElement = NewGridElement;
		PowerArmorGrid.Elements.Add(NewGridElement);
		return true;
	}
	return false;
}

bool UMPABlueprintFunctionLibrary::MoveModuleToPosition(FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& NewPosition, const FGuid& ElementGuid)
{
	TArray<FGuid> OverlappingElementGuids;
	FMPAPowerArmorElementDescriptor MovedElementDescriptor;
	int32 MovedElementIndex{INDEX_NONE};
	if (CanMoveModuleTo(PowerArmorGrid, ElementGuid, NewPosition, OverlappingElementGuids) && FindModuleByGuid(PowerArmorGrid, ElementGuid, MovedElementDescriptor, MovedElementIndex))
	{
		PowerArmorGrid.Elements[MovedElementIndex].Position = NewPosition;
		return true;
	}
	return false;
}

bool UMPABlueprintFunctionLibrary::DecomposePowerArmorStateToGrid(const FInventoryStack& InventoryStack, FMPAPowerArmorGridDescriptor& OutPowerArmorGrid)
{
	const FIntPoint ArmorGridSize = UMPAArmorModuleDescriptor::GetPowerArmorGridSize(InventoryStack.Item.GetItemClass());
	if (ArmorGridSize.Size() == 0)
	{
		return false;
	}

	OutPowerArmorGrid.GridSize = ArmorGridSize;
	OutPowerArmorGrid.Elements.Reset();
	if (const FMPAPowerArmorItemState* PowerArmorItemState = InventoryStack.Item.GetItemState().GetValuePtr<FMPAPowerArmorItemState>())
	{
		OutPowerArmorGrid.Elements.Reserve(PowerArmorItemState->Elements.Num());
		for (const FMPAPowerArmorGridElementState& ElementState : PowerArmorItemState->Elements)
		{
			FMPAPowerArmorElementDescriptor ElementDescriptor{};
			ElementDescriptor.ElementGuid = ElementState.ElementGuid;
			ElementDescriptor.Position = ElementState.Position;
			ElementDescriptor.Type = ElementState.Type;
			ElementDescriptor.Recipe = ElementState.Recipe;
			OutPowerArmorGrid.Elements.Add(ElementDescriptor);
		}
	}
	return true;
}

void UMPABlueprintFunctionLibrary::SanitizeArmorGridDescriptor(const FMPAPowerArmorGridDescriptor& GridDescriptor, FMPAPowerArmorGridDescriptor& OutSanitizedGridDescriptor)
{
	OutSanitizedGridDescriptor.GridSize = GridDescriptor.GridSize;
	OutSanitizedGridDescriptor.Elements.Reset();

	TArray<FGuid> AlreadyPlacedElementIds;
	for (const FMPAPowerArmorElementDescriptor& NewElementDescriptor : GridDescriptor.Elements)
	{
		TArray<FGuid> OverlappingElementGuids;
		if (NewElementDescriptor.ElementGuid.IsValid() && !AlreadyPlacedElementIds.Contains(NewElementDescriptor.ElementGuid) &&
			NewElementDescriptor.Type && NewElementDescriptor.Recipe && GetModuleDescriptorFromRecipe(NewElementDescriptor.Recipe) == NewElementDescriptor.Type &&
			CanPlaceModuleAt(OutSanitizedGridDescriptor, NewElementDescriptor.Type, NewElementDescriptor.Position, OverlappingElementGuids))
		{
			OutSanitizedGridDescriptor.Elements.Add(NewElementDescriptor);
			AlreadyPlacedElementIds.Add(NewElementDescriptor.ElementGuid);
		}
	}
}

bool UMPABlueprintFunctionLibrary::CalculatePowerArmorModificationData(const FInventoryStack& InventoryStack, const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, bool bNoCostEnabled, FMPAPowerArmorModificationData& OutArmorModificationData, bool& bOutHasAnyChanges)
{
	OutArmorModificationData = FMPAPowerArmorModificationData{};
	
	const FIntPoint ArmorGridSize = UMPAArmorModuleDescriptor::GetPowerArmorGridSize(InventoryStack.Item.GetItemClass());
	if (ArmorGridSize.Size() == 0)
	{
		return false;
	}

	// Collect existing elements by their unique identifiers
	TMap<FGuid, FMPAPowerArmorGridElementState> CurrentElementStates;
	if (const FMPAPowerArmorItemState* CurrentItemState = InventoryStack.Item.GetItemState().GetValuePtr<FMPAPowerArmorItemState>())
	{
		for (const FMPAPowerArmorGridElementState& ElementState : CurrentItemState->Elements)
		{
			CurrentElementStates.Add(ElementState.ElementGuid, ElementState);
		}
	}

	FMPAPowerArmorItemState NewItemState;

	// Sanitize power armor grid provided and assemble a new item state from it
	FMPAPowerArmorGridDescriptor SanitizedPowerArmorGrid;
	SanitizedPowerArmorGrid.GridSize = ArmorGridSize;
	TMap<FGuid, FMPAPowerArmorElementDescriptor> NewElementDescriptors;
	for (const FMPAPowerArmorElementDescriptor& RawElementDescriptor : NewPowerArmorGrid.Elements)
	{
		// Skip elements with invalid recipes
		if (RawElementDescriptor.Recipe == nullptr)
		{
			continue;
		}

		FMPAPowerArmorElementDescriptor SanitizedElementDescriptor;
		SanitizedElementDescriptor.ElementGuid = RawElementDescriptor.ElementGuid;
		SanitizedElementDescriptor.Recipe = RawElementDescriptor.Recipe;
		SanitizedElementDescriptor.Type = GetModuleDescriptorFromRecipe(SanitizedElementDescriptor.Recipe);
		SanitizedElementDescriptor.Position = RawElementDescriptor.Position;

		// Skip elements with invalid element types
		if (SanitizedElementDescriptor.Type == nullptr)
		{
			continue;
		}

		// Skip elements that cannot be placed at their specified position in the new grid
		TArray<FGuid> OverlappingElementGuids;
		if (!CanPlaceModuleAt(SanitizedPowerArmorGrid, SanitizedElementDescriptor.Type, SanitizedElementDescriptor.Position, OverlappingElementGuids))
		{
			continue;
		}

		// Skip elements that are not uniquely identified
		if (NewElementDescriptors.Contains(SanitizedElementDescriptor.ElementGuid))
		{
			continue;
		}

		FMPAPowerArmorGridElementState ResultElementState;
		ResultElementState.ElementGuid = SanitizedElementDescriptor.ElementGuid;
		ResultElementState.Recipe = SanitizedElementDescriptor.Recipe;
		ResultElementState.Type = SanitizedElementDescriptor.Type;
		ResultElementState.Position = SanitizedElementDescriptor.Position;

		// Check if this is an element that already exists in the current item descriptor
		if (const FMPAPowerArmorGridElementState* ExistingElementState = CurrentElementStates.Find(SanitizedElementDescriptor.ElementGuid))
		{
			// Skip elements that already exist in the current item state but have a mismatched recipe or type
			if (SanitizedElementDescriptor.Recipe != ExistingElementState->Recipe || SanitizedElementDescriptor.Type != ExistingElementState->Type)
			{
				continue;
			}
			// Carry over the type specific data from the existing element to the new element
			ResultElementState.TypeSpecificData = ExistingElementState->TypeSpecificData;

			// Position has changed, e.g. element has been moved, add assembly time plus disassembly time to the total time
			if (ExistingElementState->Position != SanitizedElementDescriptor.Position)
			{
				OutArmorModificationData.TotalModificationTime += GetModuleDisassemblyTime(*ExistingElementState) +
					GetModuleAssemblyTime(SanitizedElementDescriptor);
				bOutHasAnyChanges = true;
			}
		}
		else
		{
			// This element is new, and as such, we need to pay the cost for installing it
			if (!bNoCostEnabled && SanitizedElementDescriptor.Recipe)
			{
				OutArmorModificationData.TotalArmorRecipeCost.Append(UFGRecipe::GetIngredients(SanitizedElementDescriptor.Recipe));
			}
			OutArmorModificationData.TotalModificationTime += GetModuleAssemblyTime(SanitizedElementDescriptor);
			bOutHasAnyChanges = true;
		}
		
		NewElementDescriptors.Add(SanitizedElementDescriptor.ElementGuid, SanitizedElementDescriptor);
		SanitizedPowerArmorGrid.Elements.Add(SanitizedElementDescriptor);
		NewItemState.Elements.Add(ResultElementState);
		OutArmorModificationData.TotalBuildComplexity += UMPAArmorModuleDescriptor::GetModuleComplexity(SanitizedElementDescriptor.Type);
	}

	// Add dismantle refunds for elements that are currently present but have been removed
	for (const TPair<FGuid, FMPAPowerArmorGridElementState>& CurrentElementPair : CurrentElementStates)
	{
		if (!NewElementDescriptors.Contains(CurrentElementPair.Key))
		{
			if (!bNoCostEnabled && CurrentElementPair.Value.Recipe)
			{
				for (const FItemAmount& RecipeIngredient : UFGRecipe::GetIngredients(CurrentElementPair.Value.Recipe))
	            {
            		OutArmorModificationData.ArmorDismantleRefunds.Add(FInventoryStack(RecipeIngredient.Amount, RecipeIngredient.ItemClass));
	            }
			}
			if (const TSubclassOf<UMPAPowerArmorBehavior> ModuleBehavior = UMPAArmorModuleDescriptor::GetArmorBehavior(CurrentElementPair.Value.Type))
			{
				ModuleBehavior.GetDefaultObject()->GetDismantleRefunds(CurrentElementPair.Value.TypeSpecificData, OutArmorModificationData.ArmorDismantleRefunds);
			}
			OutArmorModificationData.TotalModificationTime += GetModuleDisassemblyTime(CurrentElementPair.Value);
			bOutHasAnyChanges = true;
		}
	}

	// Consolidate total cost and dismantle refunds now
	UFGInventoryLibrary::ConsolidateItemsAmount(OutArmorModificationData.TotalArmorRecipeCost);
	UFGInventoryLibrary::ConsolidateInventoryItems(OutArmorModificationData.ArmorDismantleRefunds);
	
	// Amortize the total cost by removing dismantle refunds matching it now
	for (int32 CostElementIndex = OutArmorModificationData.TotalArmorRecipeCost.Num() - 1; CostElementIndex >= 0; CostElementIndex--)
	{
		FItemAmount& CurrentItemCost = OutArmorModificationData.TotalArmorRecipeCost[CostElementIndex];

		for (int32 RefundElementIndex = OutArmorModificationData.ArmorDismantleRefunds.Num() - 1; RefundElementIndex >= 0 && CurrentItemCost.Amount > 0; RefundElementIndex--)
		{
			FInventoryStack& CurrentRefundStack = OutArmorModificationData.ArmorDismantleRefunds[RefundElementIndex];
			if (CurrentRefundStack.Item.GetItemClass() != CurrentItemCost.ItemClass)
			{
				continue;
			}

			const int32 AmountOfItemsToTake = FMath::Min(CurrentItemCost.Amount, CurrentRefundStack.NumItems);
			CurrentRefundStack.NumItems -= AmountOfItemsToTake;
			CurrentItemCost.Amount -= AmountOfItemsToTake;

			if (CurrentRefundStack.NumItems <= 0)
			{
				OutArmorModificationData.ArmorDismantleRefunds.RemoveAtSwap(RefundElementIndex);
			}
		}
		
		if (CurrentItemCost.Amount <= 0)
		{
			OutArmorModificationData.TotalArmorRecipeCost.RemoveAtSwap(CostElementIndex);
		}
	}

	OutArmorModificationData.InputArmorStack = InventoryStack;
	OutArmorModificationData.ResultArmorStack = FInventoryStack(InventoryStack.NumItems, InventoryStack.Item.GetItemClass());
	OutArmorModificationData.ResultArmorStack.Item.SetItemState(FFGDynamicStruct{NewItemState});
	return true;
}

float UMPABlueprintFunctionLibrary::GetModuleAssemblyTime(const FMPAPowerArmorElementDescriptor& ElementDescriptor)
{
	return ElementDescriptor.Recipe ? FMath::Max(UFGRecipe::GetManufacturingDuration(ElementDescriptor.Recipe), 1.0f) : 0.0f;
}

float UMPABlueprintFunctionLibrary::GetModuleDisassemblyTime(const FMPAPowerArmorGridElementState& ElementState)
{
	return ElementState.Recipe ? FMath::Max(UFGRecipe::GetManufacturingDuration(ElementState.Recipe) * 0.2f, 1.0f) : 0.0f;
}

bool UMPABlueprintFunctionLibrary::IsItemCategoryCollapsed(const AFGPlayerState* PlayerState, const TSubclassOf<UFGItemCategory> ItemCategory)
{
	if (PlayerState && ItemCategory)
	{
		return const_cast<AFGPlayerState*>(PlayerState)->GetCollapsedItemCategories().Contains(ItemCategory);
	}
	return false;
}

USlateBrushAsset* UMPABlueprintFunctionLibrary::CreateDynamicBrushAsset(UObject* Outer, const FSlateBrush& Brush)
{
	UObject* CheckedOuter = IsValid(Outer) ? Outer : GetTransientPackage();
	USlateBrushAsset* NewBrushAsset = NewObject<USlateBrushAsset>(CheckedOuter);
	NewBrushAsset->Brush = Brush;
	return NewBrushAsset;
}

FLinearColor UMPABlueprintFunctionLibrary::GetColorAndOpacityTint(FPaintContext& PaintContext)
{
	return PaintContext.WidgetStyle.GetColorAndOpacityTint();
}

bool UMPABlueprintFunctionLibrary::AreCostArraysIdentical(const TArray<FItemAmount>& CostA, const TArray<FItemAmount>& CostB)
{
	if (CostA.Num() != CostB.Num())
	{
		return false;
	}
	for (int32 CostIndex = 0; CostIndex < CostA.Num(); CostIndex++)
	{
		if (CostA[CostIndex].ItemClass != CostB[CostIndex].ItemClass || CostA[CostIndex].Amount != CostB[CostIndex].Amount)
		{
			return false;
		}
	}
	return true;
}
