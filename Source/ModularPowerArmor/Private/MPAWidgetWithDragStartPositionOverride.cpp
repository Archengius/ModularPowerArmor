// See LICENSE.txt for licensing information

#include "MPAWidgetWithDragStartPositionOverride.h"

void UMPAWidgetWithDragStartPositionOverride::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if ( OutOperation )
	{
		// Implementation detail: SObjectWidget will initiate drag if OutOperation is not NULL
		// It will also take MyGeometry.GetAbsolutePosition() as the starting position for the drag
		// Additionally, we know that FSlateApplication::RoutePointerMoveEvent will take a copy of widget geometry as FWidgetAndPointer object
		// As such, this geometry will not be used once OnDragDetected is dispatched, so we can actually const cast it here and
		// overwrite the position with our desired drag position to override the start position
		const FVector2D AbsoluteDragStartPosition = Inverse(InGeometry.GetAccumulatedRenderTransform()).TransformVector(LocalDragStartPosition);
		const_cast<FGeometry&>(InGeometry).AppendTransform(FSlateLayoutTransform(AbsoluteDragStartPosition));
	}
}

void UMPAWidgetWithDragStartPositionOverride::SetLocalDragStartPositionOverride(const FVector2D& NewLocalDragStartPosition)
{
	LocalDragStartPosition = NewLocalDragStartPosition;
}
