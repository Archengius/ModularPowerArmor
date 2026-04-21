// See LICENSE.txt for licensing information

#include "Behaviors/MPAPowerAdapterBehavior.h"
#include "FGBuildable.h"
#include "FGBuildableSubsystem.h"
#include "FGPowerConnectionComponent.h"
#include "FGPowerInfoComponent.h"
#include "FGSplineBuildableInterface.h"
#include "MPAModularPowerArmor.h"
#include "UnrealNetwork.h"

void UMPAPowerAdapterBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);

	GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPAExternalPowerConnectionManager>();
}

float UMPAPowerAdapterBehavior::GetMaximumReceivedEnergy() const
{
	return FMath::Max(EnergyCapacity - EnergyStored, 0.0f);
}

void UMPAPowerAdapterBehavior::ReceiveEnergy(const float EnergyAmount)
{
	const float ReceivedEnergy = FMath::Min(EnergyAmount, GetMaximumReceivedEnergy());
	if (ReceivedEnergy > 0.0f)
	{
		EnergyStored += ReceivedEnergy;
		MarkItemStateDirty();
	}
}

void UMPAExternalPowerConnectionManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, LocalPowerInfo);
	DOREPLIFETIME(ThisClass, LocalPowerConnection);
	DOREPLIFETIME(ThisClass, ActivePowerConnection);
}

void UMPAExternalPowerConnectionManager::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	
	AMPAModularPowerArmor* ModularPowerArmor = GetOuterAMPAModularPowerArmor();
	LocalPowerInfo = NewObject<UFGPowerInfoComponent>(ModularPowerArmor);
	LocalPowerInfo->RegisterComponent();
	
	LocalPowerConnection = NewObject<UFGPowerConnectionComponent>(ModularPowerArmor);
	LocalPowerConnection->SetupAttachment(ModularPowerArmor->GetRootComponent());
	LocalPowerConnection->RegisterComponent();
}

void UMPAExternalPowerConnectionManager::BeginPlay()
{
	Super::BeginPlay();

	const AMPAModularPowerArmor* ModularPowerArmor = GetOuterAMPAModularPowerArmor();
	if (ModularPowerArmor->HasAuthority())
	{
		LocalPowerInfo->SetMaximumTargetConsumption(CurrentMaximumPowerConsumption);
		LocalPowerConnection->SetupAttachment(ModularPowerArmor->GetRootComponent());
		LocalPowerConnection->SetPowerInfo(LocalPowerInfo);
	}
}

void UMPAExternalPowerConnectionManager::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	const AMPAModularPowerArmor* ModularPowerArmor = GetOuterAMPAModularPowerArmor();
	if (ModularPowerArmor->HasAuthority())
	{
		TArray<UMPAPowerAdapterBehavior*> PowerAdapters;
		for (UMPAPowerArmorBehavior* PowerArmorBehavior : ModularPowerArmor->GetArmorBehaviors())
		{
			if (UMPAPowerAdapterBehavior* PowerAdapterBehavior = Cast<UMPAPowerAdapterBehavior>(PowerArmorBehavior))
			{
				PowerAdapters.Add(PowerAdapterBehavior);
			}
		}
		
		ChargeFromGridPowerConnection(PowerAdapters, DeltaTime);
		RecalculatePowerConsumption(PowerAdapters);
		
		if (!PowerAdapters.IsEmpty())
		{
			float AverageConnectionRange = 0.0f;
			for (const UMPAPowerAdapterBehavior* PowerAdapterBehavior : PowerAdapters)
			{
				AverageConnectionRange += PowerAdapterBehavior->GetPowerGridConnectionRange();
			}
			AverageConnectionRange /= PowerAdapters.Num();
			UpdateCurrentPowerConnection(AverageConnectionRange, DeltaTime);
		}
	}
}

void UMPAExternalPowerConnectionManager::EndPlay()
{
	Super::EndPlay();
	
	LocalPowerConnection->ClearHiddenConnections();
	LocalPowerConnection->DestroyComponent();
	LocalPowerInfo->DestroyComponent();
}

void UMPAExternalPowerConnectionManager::RecalculatePowerConsumption(const TArray<UMPAPowerAdapterBehavior*>& PowerAdapters)
{
	float NewMaxPowerConsumption = 0.0f;
	float NewTargetPowerConsumption = 0.0f;
	for (const UMPAPowerAdapterBehavior* PowerAdapterBehavior : PowerAdapters)
	{
		const float NewPowerConsumption = FMath::Min(PowerAdapterBehavior->GetMaximumReceivedEnergy(), PowerAdapterBehavior->GetMaximumChargeRate());
		NewTargetPowerConsumption += NewPowerConsumption;
		NewMaxPowerConsumption += PowerAdapterBehavior->GetMaximumChargeRate();
	}
		
	// Update current power consumption if it has changed
	const float LastTargetPowerConsumption = LocalPowerInfo->GetTargetConsumption();
	if (!FMath::IsNearlyEqual(NewTargetPowerConsumption, LastTargetPowerConsumption))
	{
		LocalPowerInfo->SetTargetConsumption(NewTargetPowerConsumption);
	}
		
	// Update maximum power consumption if it has changed
	if (!FMath::IsNearlyEqual(NewMaxPowerConsumption, CurrentMaximumPowerConsumption))
	{
		CurrentMaximumPowerConsumption = NewMaxPowerConsumption;
		LocalPowerInfo->SetMaximumTargetConsumption(NewMaxPowerConsumption);
	}
}

void UMPAExternalPowerConnectionManager::ChargeFromGridPowerConnection(const TArray<UMPAPowerAdapterBehavior*>& PowerAdapters, const float DeltaTime)
{
	float TotalCurrentPowerConsumption = 0.0f;
	TArray<float> CurrentPowerConsumptionPerAdapter;
		
	for (const UMPAPowerAdapterBehavior* PowerAdapterBehavior : PowerAdapters)
	{
		const float PowerConsumption = FMath::Min(PowerAdapterBehavior->GetMaximumReceivedEnergy(), PowerAdapterBehavior->GetMaximumChargeRate());
		TotalCurrentPowerConsumption += PowerConsumption;
		CurrentPowerConsumptionPerAdapter.Add(PowerConsumption);
	}

	// Charge power adapters using the energy received from the grid last frame
	if (LocalPowerInfo->HasPower() && LocalPowerInfo->GetTargetConsumption() > 0.0f && TotalCurrentPowerConsumption > 0.0f)
	{
		const float TotalActualPowerConsumption = LocalPowerInfo->GetActualConsumption();
		for (int32 PowerAdapterIndex = 0; PowerAdapterIndex < CurrentPowerConsumptionPerAdapter.Num(); PowerAdapterIndex++)
		{
			const float PowerConsumptionFraction = CurrentPowerConsumptionPerAdapter[PowerAdapterIndex] / TotalCurrentPowerConsumption;
			const float ActualPowerConsumption = FMath::Min(TotalActualPowerConsumption * PowerConsumptionFraction, CurrentPowerConsumptionPerAdapter[PowerAdapterIndex]);
			if (ActualPowerConsumption > 0.0f)
			{
				PowerAdapters[PowerAdapterIndex]->ReceiveEnergy(ActualPowerConsumption * DeltaTime);
			}
		}
	}
}

void UMPAExternalPowerConnectionManager::UpdateCurrentPowerConnection(const float ConnectionSearchRadius, const float DeltaTime)
{
	const FVector CurrentPlayerLocation = GetOuterAMPAModularPowerArmor()->GetActorLocation();
	float ClosestPowerConnectionDistance = UE_BIG_NUMBER;
	UFGPowerConnectionComponent* ClosestPowerConnection = nullptr;
	
	if (const AFGBuildableSubsystem* BuildableSubsystem = AFGBuildableSubsystem::Get( this ))
	{
		TArray<AFGBuildable*> NearbyBuildables;
		BuildableSubsystem->GetNearestBuildables(NearbyBuildables, CurrentPlayerLocation, ConnectionSearchRadius);
		
		for (AFGBuildable* Buildable : NearbyBuildables)
		{
			if (Buildable->GetNumPowerConnectionsCached() > 0)
			{
				const IFGSplineBuildableInterface* SplineBuildableInterface = Cast<IFGSplineBuildableInterface>(Buildable);
				TArray<UFGPowerConnectionComponent*> PowerConnectionComponents;
				Buildable->GetComponents(PowerConnectionComponents);
			
				for (UFGPowerConnectionComponent* PowerConnectionComponent : PowerConnectionComponents)
				{
					if (!PowerConnectionComponent->IsHidden() && PowerConnectionComponent->HasPower())
					{
						FVector PowerConnectionLocation = PowerConnectionComponent->GetComponentLocation();
						if (SplineBuildableInterface != nullptr)
						{
							PowerConnectionLocation = SplineBuildableInterface->GetSplineComponent()->FindLocationClosestToWorldLocation(CurrentPlayerLocation, ESplineCoordinateSpace::World);
						}
						const float DistanceToPowerConnection = FVector::Distance(CurrentPlayerLocation, PowerConnectionLocation);
						if (DistanceToPowerConnection <= ConnectionSearchRadius && DistanceToPowerConnection < ClosestPowerConnectionDistance)
						{
							ClosestPowerConnection = PowerConnectionComponent;
							ClosestPowerConnectionDistance = DistanceToPowerConnection;
						}
					}
				}
			}
		}
	}

	float DistanceToCurrentConnection = UE_BIG_NUMBER;
	const bool bIsActivePowerConnectionValid = IsValid(ActivePowerConnection) && !ActivePowerConnection->IsHidden() && ActivePowerConnection->HasPower();
	if (bIsActivePowerConnectionValid)
	{
		const IFGSplineBuildableInterface* SplineBuildableInterface = Cast<IFGSplineBuildableInterface>(ActivePowerConnection->GetOwner());
		FVector PowerConnectionLocation = ActivePowerConnection->GetComponentLocation();
		if (SplineBuildableInterface != nullptr)
		{
			PowerConnectionLocation = SplineBuildableInterface->GetSplineComponent()->FindLocationClosestToWorldLocation(CurrentPlayerLocation, ESplineCoordinateSpace::World);
		}
		DistanceToCurrentConnection = FVector::Distance(CurrentPlayerLocation, PowerConnectionLocation);
	}

	if (ClosestPowerConnection != nullptr && ClosestPowerConnectionDistance < DistanceToCurrentConnection)
	{
		PowerConnectionGraceTime = 0.0f;
		if (ActivePowerConnection != ClosestPowerConnection)
		{
			LocalPowerConnection->ClearHiddenConnections();
			LocalPowerConnection->AddHiddenConnection(ClosestPowerConnection);
			ActivePowerConnection = ClosestPowerConnection;
		}
	}
	else if (ActivePowerConnection != nullptr)
	{
		PowerConnectionGraceTime += DeltaTime;
		if (PowerConnectionGraceTime >= 1.0f || !bIsActivePowerConnectionValid)
		{
			LocalPowerConnection->ClearHiddenConnections();
			ActivePowerConnection = nullptr;
			PowerConnectionGraceTime = 0.0f;
		}
	}
}
