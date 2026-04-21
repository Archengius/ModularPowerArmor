// See LICENSE.txt for licensing information

#include "Behaviors/MPAPowerBatteryBehavior.h"

UMPAPowerBatteryBehavior::UMPAPowerBatteryBehavior()
{
	EnergyCapacity = 10000.0f;
}

float UMPAPowerBatteryBehavior::GetMaxExtractedEnergy() const
{
	return EnergyStored;
}

bool UMPAPowerBatteryBehavior::ExtractEnergy(const float EnergyAmount)
{
	return ConsumeEnergy(EnergyAmount);
}
