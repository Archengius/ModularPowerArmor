// See LICENSE.txt for licensing information

#include "Behaviors/MPAArmorPowerSystem.h"
#include "MPAModularPowerArmor.h"
#include "MPAPowerArmorBehavior.h"
#include "UnrealNetwork.h"

void IMPAArmorPowerSinkInterface::CreatePowerSystem()
{
	const UMPAPowerArmorBehavior* PowerArmorBehavior = CastChecked<UMPAPowerArmorBehavior>(this);
	PowerArmorBehavior->GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPAArmorPowerSystem>();
}

void IMPAArmorPowerSourceInterface::CreatePowerSystem()
{
	const UMPAPowerArmorBehavior* PowerArmorBehavior = CastChecked<UMPAPowerArmorBehavior>(this);
	PowerArmorBehavior->GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPAArmorPowerSystem>();
}

void UMPAArmorPowerSystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, TotalPowerStored);
	DOREPLIFETIME(ThisClass, TotalPowerCapacity);
	DOREPLIFETIME(ThisClass, AveragePowerInputOutput);
}

void UMPAArmorPowerSystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	TArray<IMPAArmorPowerSourceInterface*, TInlineAllocator<16>> PowerSources;
	TArray<IMPAArmorPowerSinkInterface*, TInlineAllocator<16>> PowerSinks;

	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetOuterAMPAModularPowerArmor()->GetArmorBehaviors())
	{
		if (IMPAArmorPowerSourceInterface* PowerSourceInterface = Cast<IMPAArmorPowerSourceInterface>(PowerArmorBehavior))
		{
			PowerSources.Add(PowerSourceInterface);	
		}
		if (IMPAArmorPowerSinkInterface* PowerSinkInterface = Cast<IMPAArmorPowerSinkInterface>(PowerArmorBehavior))
		{
			PowerSinks.Add(PowerSinkInterface);	
		}
	}
	
	Algo::Sort(PowerSources, [](const IMPAArmorPowerSourceInterface* A, const IMPAArmorPowerSourceInterface* B)
	{
		return A->GetDischargePriority() > B->GetDischargePriority();
	});
	Algo::Sort(PowerSinks, [](const IMPAArmorPowerSinkInterface* A, const IMPAArmorPowerSinkInterface* B)
	{
		return A->GetChargingPriority() > B->GetChargingPriority();
	});

	TArray<float, TInlineAllocator<16>> PowerSinkEnergyTransferred;
	PowerSinkEnergyTransferred.SetNum(PowerSinks.Num());

	for (IMPAArmorPowerSourceInterface* PowerSourceInterface : PowerSources)
	{
		const float StoredEnergy = PowerSourceInterface->GetMaxExtractedEnergy();
		const float DischargeLimit = PowerSourceInterface->GetMaximumDischargeRate() * DeltaTime;
		float TotalEnergyAvailable = DischargeLimit > 0.0f ? FMath::Min(StoredEnergy, DischargeLimit) : StoredEnergy;

		if (TotalEnergyAvailable > 0.0f)
		{
			const bool bShouldChargeBatteries = !PowerSourceInterface->IsBatterySource();
			float TotalEnergyTransmitted = 0.0f;
			
			for (int32 PowerSinkIndex = 0; PowerSinkIndex < PowerSinks.Num(); PowerSinkIndex++)
			{
				IMPAArmorPowerSinkInterface* PowerSinkInterface = PowerSinks[PowerSinkIndex];
				const float ChargeLimit = PowerSinkInterface->GetMaximumChargeRate() * DeltaTime;
				const float EnergyAmount = ChargeLimit > 0.0f ? FMath::Min(TotalEnergyAvailable, ChargeLimit - PowerSinkEnergyTransferred[PowerSinkIndex]) : TotalEnergyAvailable;
				
				if (EnergyAmount > 0.0f && (bShouldChargeBatteries || !PowerSinkInterface->IsBatterySink()))
				{
					const float EnergyTransferred = PowerSinkInterface->ReceiveEnergy(EnergyAmount);

					if (EnergyTransferred > 0.0f)
					{
						PowerSinkEnergyTransferred[PowerSinkIndex] += EnergyTransferred;
						TotalEnergyTransmitted += EnergyTransferred;
						TotalEnergyAvailable -= EnergyTransferred;
					}
				}
			}

			if (TotalEnergyTransmitted > 0.0f)
			{
				PowerSourceInterface->ExtractEnergy(TotalEnergyTransmitted);
			}
		}
	}

	const float LastTotalPowerStored = TotalPowerStored;
	TotalPowerStored = 0.0f;
	TotalPowerCapacity = 0.0f;
	int32 NumPowerSinksWithKnownCapacity = 0;
	for (const IMPAArmorPowerSinkInterface* PowerSinkInterface : PowerSinks)
	{
		const float PowerCapacity = PowerSinkInterface->GetMaxEnergyCapacity();
		if (PowerCapacity > 0.0f)
		{
			TotalPowerStored += FMath::Min(PowerSinkInterface->GetEnergyStored(), PowerCapacity);
			TotalPowerCapacity += PowerCapacity;
			NumPowerSinksWithKnownCapacity++;
		}
	}
	if (NumPowerSinksWithKnownCapacity > 0)
	{
		TotalPowerStored /= NumPowerSinksWithKnownCapacity;
		TotalPowerCapacity /= NumPowerSinksWithKnownCapacity;
	}
	if (DeltaTime > 0.0f)
	{
		const float EstimatedPowerInputOutput = (TotalPowerStored - LastTotalPowerStored) / DeltaTime;
		const float ClampedDeltaTime = FMath::Min(DeltaTime, 1.0f);
		AveragePowerInputOutput = AveragePowerInputOutput * (1.0f - ClampedDeltaTime) + EstimatedPowerInputOutput * ClampedDeltaTime;
	}
}

void UMPAArmorPowerSystem::GetPowerStats(float& OutTotalPowerStored, float& OutTotalPowerCapacity, float& OutAveragePowerInputOutput) const
{
	OutTotalPowerStored = TotalPowerStored;
	OutTotalPowerCapacity = TotalPowerCapacity;
	OutAveragePowerInputOutput = AveragePowerInputOutput;
}
