// See LICENSE.txt for licensing information

#include "MPAArmorModuleDescriptor.h"
#include "FGEquipment.h"
#include "FGEquipmentDescriptor.h"
#include "MPAModularPowerArmor.h"

UMPAArmorModuleDescriptor::UMPAArmorModuleDescriptor()
{
	mForm = EResourceForm::RF_INVALID;
	mStackSize = EStackSize::SS_ONE;
}

FIntPoint UMPAArmorModuleDescriptor::GetModuleSize(const TSubclassOf<UMPAArmorModuleDescriptor> Type)
{
	return Type ? Type.GetDefaultObject()->ModuleGridSize : FIntPoint();
}

TSubclassOf<UMPAPowerArmorBehavior> UMPAArmorModuleDescriptor::GetArmorBehavior(const TSubclassOf<UMPAArmorModuleDescriptor> Type)
{
	return Type ? Type.GetDefaultObject()->ArmorBehavior : nullptr;
}

int32 UMPAArmorModuleDescriptor::GetModuleComplexity(const TSubclassOf<UMPAArmorModuleDescriptor> Type)
{
	return Type ? Type.GetDefaultObject()->ModuleComplexity : 0;
}

FIntPoint UMPAArmorModuleDescriptor::GetPowerArmorGridSize(const TSubclassOf<UFGItemDescriptor> Type)
{
	if (Type && Type->IsChildOf<UFGEquipmentDescriptor>())
	{
		if (const TSubclassOf<AMPAModularPowerArmor> PowerArmorClass = UFGEquipmentDescriptor::GetEquipmentClass(Type).Get())
		{
			return PowerArmorClass.GetDefaultObject()->GetArmorGridSize();
		}
	}
	return FIntPoint{ForceInit};
}
