// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "FGDynamicStruct.h"
#include "FGInventoryComponent.h"
#include "ItemAmount.h"
#include "SubclassOf.h"
#include "MPAPowerArmorItemState.generated.h"

class UFGItemCategory;
class UFGRecipe;
class UMPAArmorModuleDescriptor;

/** Represents a descriptor for the power armor element when doing the assembly of the power armor */
USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAPowerArmorElementDescriptor
{
	GENERATED_BODY()

	/** Unique identifier of this element */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	FGuid ElementGuid{};

	/** Position of the element from the top left corner */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	FIntPoint Position{ForceInit};

	/** Recipe for the creation of this element */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	TSubclassOf<UFGRecipe> Recipe;

	/** Type of this element */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	TSubclassOf<UMPAArmorModuleDescriptor> Type;
};

/** Represents a power armor grid with desired element placement */
USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAPowerArmorGridDescriptor
{
	GENERATED_BODY()

	/** Size of the grid in units */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Grid")
	FIntPoint GridSize{ForceInit};
	
	/** All the element descriptors for this grid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Grid")
	TArray<FMPAPowerArmorElementDescriptor> Elements;
};


USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAPowerArmorGridElementState
{
	GENERATED_BODY()

	/** Unique identifier of this element */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	FGuid ElementGuid{};

	/** Position of the element from the top left corner */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	FIntPoint Position{ForceInit};

	/** Type of this element */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	TSubclassOf<UMPAArmorModuleDescriptor> Type;

	/** Recipe the element was created with */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	TSubclassOf<UFGRecipe> Recipe;

	/** Additional data for the element specific to the behavior type */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Element")
	FFGDynamicStruct TypeSpecificData;
};

USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAPowerArmorItemState
{
	GENERATED_BODY()

	/** All elements in the power armor grid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Power Armor Grid")
	TArray<FMPAPowerArmorGridElementState> Elements;
};

/** Describes an armor modification descriptor */
USTRUCT(BlueprintType)
struct MODULARPOWERARMOR_API FMPAPowerArmorModificationData
{
	GENERATED_BODY()

	/** Item stack representing the original input armor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	FInventoryStack InputArmorStack;  

	/** Total combined cost of all the armor recipes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	TArray<FItemAmount> TotalArmorRecipeCost;

	/** Refunds returned from removing components from the existing armor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	TArray<FInventoryStack> ArmorDismantleRefunds;

	/** Total amount of time it takes to perform the modification */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	float TotalModificationTime{0.0f};

	/** Total complexity of the build with all modules combined */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	int32 TotalBuildComplexity{0};

	/** Armor stack produced as a result of this recipe */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Armor Workstation")
	FInventoryStack ResultArmorStack;
};
