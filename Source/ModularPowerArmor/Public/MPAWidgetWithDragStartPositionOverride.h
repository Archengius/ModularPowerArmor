// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MPAWidgetWithDragStartPositionOverride.generated.h"

UCLASS()
class MODULARPOWERARMOR_API UMPAWidgetWithDragStartPositionOverride : public UUserWidget
{
	GENERATED_BODY()

	// Begin UUserWidget interface
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	// End UUserWidget interface
protected:
	/** Allows overriding the position from which the drag animation will be started */
	UFUNCTION(BlueprintCallable, Category="User Interface")
	void SetLocalDragStartPositionOverride(const FVector2D& NewLocalDragStartPosition);

	FVector2D LocalDragStartPosition{ForceInit};
};

