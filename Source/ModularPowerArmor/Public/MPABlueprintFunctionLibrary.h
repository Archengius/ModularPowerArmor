// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "ItemAmount.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Slate/SlateBrushAsset.h"
#include "MPABlueprintFunctionLibrary.generated.h"

struct FPaintContext;
struct FMPAPowerArmorModificationData;
class UFGItemCategory;
class AFGPlayerState;
struct FMPAPowerArmorGridElementState;
struct FInventoryStack;
struct FMPAPowerArmorElementDescriptor;
struct FMPAPowerArmorGridDescriptor;
class UFGRecipe;
class UMPAArmorModuleDescriptor;

UCLASS()
class MODULARPOWERARMOR_API UMPABlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Returns true if the given rect is within the armor grid bounds */
	static bool IsRectWithinGridBounds(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntRect& Rect);

	/** Returns module descriptor produced from the given recipe */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static TSubclassOf<UMPAArmorModuleDescriptor> GetModuleDescriptorFromRecipe(TSubclassOf<UFGRecipe> Recipe);

	/** Attempts to find a module with the given element guid */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static bool FindModuleByGuid(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FGuid& ElementGuid, FMPAPowerArmorElementDescriptor& OutElement, int32& OutElementIndex);

	/** Attempts to find a module that occupies the given position, and returns true and the module data if found, or false otherwise */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static bool FindModuleAtPosition(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, FMPAPowerArmorElementDescriptor& OutElement, int32& OutElementIndex);

	/** Returns true if the module can be placed at the given position in the grid */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool CanPlaceModuleAt(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, TSubclassOf<UMPAArmorModuleDescriptor> Type, const FIntPoint& Position, TArray<FGuid>& OutOverlappingElementIds);

	/** Returns true if the module can be moved to a given position in the grid */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool CanMoveModuleTo(const FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FGuid& ElementGuid, const FIntPoint& NewPosition, TArray<FGuid>& OutOverlappingElementIds);

	/** Removes the module that overlaps the given position. Returns true if module was removed */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool RemoveModuleAtPosition(UPARAM(Ref) FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, FMPAPowerArmorElementDescriptor& OutRemovedElement);

	/** Adds the module to the given position if it is possible. Returns false if it is not possible */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool PlaceModuleAtPosition(UPARAM(Ref) FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& Position, TSubclassOf<UFGRecipe> Recipe, FMPAPowerArmorElementDescriptor& OutPlacedElement);

	/** Moves the module from its original position to a new position */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool MoveModuleToPosition(UPARAM(Ref) FMPAPowerArmorGridDescriptor& PowerArmorGrid, const FIntPoint& NewPosition, const FGuid& ElementGuid);

	/** Deconstructs the given inventory stack of power armor to the armor grid descriptor */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool DecomposePowerArmorStateToGrid(const FInventoryStack& InventoryStack, FMPAPowerArmorGridDescriptor& OutPowerArmorGrid);

	/** Sanitizes the armor grid descriptor potentially received from a client */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static void SanitizeArmorGridDescriptor(const FMPAPowerArmorGridDescriptor& GridDescriptor, FMPAPowerArmorGridDescriptor& OutSanitizedGridDescriptor);

	/** Calculates the cost and dismantle refunds, as well as new armor item stack, based on the existing armor stack and the new power grid layout */
	UFUNCTION(BlueprintCallable, Category = "Power Armor Grid")
	static bool CalculatePowerArmorModificationData(const FInventoryStack& InventoryStack, const FMPAPowerArmorGridDescriptor& NewPowerArmorGrid, bool bNoCostEnabled, FMPAPowerArmorModificationData& OutArmorModificationData, bool& bOutHasAnyChanges);

	/** Returns the assembly time of the given module */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static float GetModuleAssemblyTime(const FMPAPowerArmorElementDescriptor& ElementDescriptor);
	
	/** Returns the disassembly time of the given module */
	UFUNCTION(BlueprintPure, Category = "Power Armor Grid")
	static float GetModuleDisassemblyTime(const FMPAPowerArmorGridElementState& ElementState);

	/** Returns true if the given item category is collapsed */
	UFUNCTION( BlueprintPure, Category = "FactoryGame|ItemCategory" )
	static bool IsItemCategoryCollapsed(const AFGPlayerState* PlayerState, TSubclassOf<UFGItemCategory> ItemCategory);

	/** Creates a slate brush asset with the given outer and the given brush */
	UFUNCTION(BlueprintCallable, Category = "Widget|Brush", meta = (DefaultToSelf = "Outer"))
	static USlateBrushAsset* CreateDynamicBrushAsset(UObject* Outer, const FSlateBrush& Brush);

	/** Returns color and opacity tint from widget style contained in the paint context */
	UFUNCTION(BlueprintCallable, Category = "Widget|Painting")
	static FLinearColor GetColorAndOpacityTint(UPARAM(Ref) FPaintContext& PaintContext);

	/** Returns true if two cost arrays are identical */
	UFUNCTION(BlueprintPure, Category = "FactoryGame|Inventory")
	static bool AreCostArraysIdentical(const TArray<FItemAmount>& CostA, const TArray<FItemAmount>& CostB);
};
