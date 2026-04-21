// See LICENSE.txt for licensing information

#include "MPAPowerArmorBehavior.h"
#include "MPAModularPowerArmor.h"
#include "Engine/NetDriver.h"

UMPAPowerArmorBehavior::UMPAPowerArmorBehavior()
{
}

UWorld* UMPAPowerArmorBehavior::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return nullptr;
	}
	return UObject::GetWorld();
}

int32 UMPAPowerArmorBehavior::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	return GetOuterAMPAModularPowerArmor()->GetFunctionCallspace(Function, Stack);
}

bool UMPAPowerArmorBehavior::CallRemoteFunction(UFunction* Function, void* Parms, FOutParmRec* OutParms, FFrame* Stack)
{
	AMPAModularPowerArmor* OwnerModularPowerArmor = GetOuterAMPAModularPowerArmor();
	if (UNetDriver* OwnerNetDriver = OwnerModularPowerArmor->GetNetDriver())
	{
		OwnerNetDriver->ProcessRemoteFunction(OwnerModularPowerArmor, Function, Parms, OutParms, Stack, this);
		return true;
	}
	return false;
}

void UMPAPowerArmorBehavior::EndPlay()
{
	// Reset audio events that we are holding in memory
	AudioEventsCache.ResetCache();
}

FFGDynamicStruct UMPAPowerArmorBehavior::SerializeToItemState() const
{
	FFGDynamicStruct ResultItemState = AllocateNewItemState();
	if (ResultItemState.IsValid())
	{
		PopulateItemState(ResultItemState);
	}
	return ResultItemState;
}

void UMPAPowerArmorBehavior::SetGridElementGuid(const FGuid& NewGridElementGuid)
{
	GridElementGuid = NewGridElementGuid;
}

void UMPAPowerArmorBehavior::MarkItemStateDirty()
{
	GetOuterAMPAModularPowerArmor()->NotifyBehaviorItemStateChanged(this);
}
