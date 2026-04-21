// See LICENSE.txt for licensing information

#include "Behaviors/MPANightVisionVisorBehavior.h"
#include "AkGameplayStatics.h"
#include "FGCharacterPlayer.h"
#include "FGPlayerController.h"
#include "FGTimeSubsystem.h"
#include "MPAModularPowerArmor.h"
#include "MPASolarPanelBehavior.h"
#include "SceneView.h"
#include "UnrealNetwork.h"
#include "Components/PostProcessComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/TextureCube.h"

UMPANightVisionVisorBehavior::UMPANightVisionVisorBehavior()
{
}

void UMPANightVisionVisorBehavior::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);
	GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPANightVisionSystem>();
}

void UMPANightVisionVisorBehavior::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetOuterAMPAModularPowerArmor()->IsLocalInstigator())
	{
		AudioEventsCache.ResetSoftReferences();
		AudioEventsCache.AddSoftAudioEvent(NightVisionEnabledSoundEvent);
		AudioEventsCache.AddSoftAudioEvent(NightVisionDisabledSoundEvent);
		AudioEventsCache.CacheAudioEvents();
		
		TArray<FSoftObjectPath> StreamedObjectPaths;
		StreamedObjectPaths.Add(AmbientCubemap.ToSoftObjectPath());
		UAssetManager::GetStreamableManager().RequestAsyncLoad(StreamedObjectPaths, FStreamableDelegate::CreateUObject(this, &UMPANightVisionVisorBehavior::OnAmbientCubemapStreamingComplete));
	}
}

bool UMPANightVisionVisorBehavior::ConsumeActivationEnergy(const float DeltaTime)
{
	return ConsumeEnergy(PowerConsumption * DeltaTime);
}

void UMPANightVisionVisorBehavior::ApplyPostProcessSettings(FPostProcessSettings& PostProcessSettings)
{
	if (StreamedAmbientCubemap)
	{
		PostProcessSettings.AmbientCubemap = StreamedAmbientCubemap;
		PostProcessSettings.AmbientCubemapIntensity = AmbientCubemapIntensity;
		PostProcessSettings.bOverride_AmbientCubemapIntensity = true;
		PostProcessSettings.AmbientCubemapTint = AmbientCubemapTint;
		PostProcessSettings.bOverride_AmbientCubemapTint = true;
	}
}

UAkAudioEvent* UMPANightVisionVisorBehavior::GetNightVisionEnabledSoundEffect() const
{
	return NightVisionEnabledSoundEvent.Get();
}

UAkAudioEvent* UMPANightVisionVisorBehavior::GetNightVisionDisabledSoundEffect() const
{
	return NightVisionDisabledSoundEvent.Get();
}

void UMPANightVisionVisorBehavior::OnAmbientCubemapStreamingComplete()
{
	StreamedAmbientCubemap = AmbientCubemap.Get();
}

void UMPANightVisionSystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, ActiveNightVisionModule);
	DOREPLIFETIME(ThisClass, bHasActiveNightVisionModule);
}

void UMPANightVisionSystem::Initialize(const FFGDynamicStruct& ItemState)
{
	Super::Initialize(ItemState);

	GetOuterAMPAModularPowerArmor()->RequireDynamicDependencyBehavior<UMPAPlayerSkyDetectionBehavior>();
}

void UMPANightVisionSystem::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetOuterAMPAModularPowerArmor()->IsLocalInstigator())
	{
		GetWorld()->OnBeginPostProcessSettings.AddUObject(this, &UMPANightVisionSystem::BeginPostProcessVolumes);
		GetWorld()->InsertPostProcessVolume(this);
		bPostProcessVolumeRegistered = true;
		
		const APlayerController* PlayerController = GetOuterAMPAModularPowerArmor()->GetOwnerPlayerController();
		if (PlayerController != nullptr && PlayerController->GetLocalPlayer())
		{
			OwnerLocalPlayerIndex = PlayerController->GetLocalPlayer()->GetLocalPlayerIndex();
		}
	}
}

void UMPANightVisionSystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (GetOuterAMPAModularPowerArmor()->HasAuthority())
	{
		const UMPAPlayerSkyDetectionBehavior* SkyDetectionBehavior = GetOuterAMPAModularPowerArmor()->FindArmorBehaviorByClass<UMPAPlayerSkyDetectionBehavior>();
		const AFGTimeOfDaySubsystem* TimeOfDaySubsystem = AFGTimeOfDaySubsystem::Get(this);
		
		const bool bIsPlayerOutside = SkyDetectionBehavior != nullptr && SkyDetectionBehavior->CanSeeSky();
		const bool bIsNightTime = TimeOfDaySubsystem != nullptr && TimeOfDaySubsystem->IsNight();
		const bool bShouldActivateNightVision = !bIsPlayerOutside || bIsNightTime;

		UMPANightVisionVisorBehavior* NewNightVisionVisorBehavior = nullptr;
		if (bShouldActivateNightVision)
		{
			for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetOuterAMPAModularPowerArmor()->GetArmorBehaviors())
			{
				UMPANightVisionVisorBehavior* VisorBehavior = Cast<UMPANightVisionVisorBehavior>(PowerArmorBehavior);
				if (VisorBehavior != nullptr && VisorBehavior->ConsumeActivationEnergy(DeltaTime))
				{
					NewNightVisionVisorBehavior = VisorBehavior;
					break;
				}
			}
		}

		if (NewNightVisionVisorBehavior != ActiveNightVisionModule)
		{
			const TSubclassOf<UMPANightVisionVisorBehavior> OldNightVisionVisorClass = ActiveNightVisionModule ? ActiveNightVisionModule->GetClass() : nullptr;
			const TSubclassOf<UMPANightVisionVisorBehavior> NewNightVisionVisorClass = NewNightVisionVisorBehavior ? NewNightVisionVisorBehavior->GetClass() : nullptr;

			ActiveNightVisionModule = NewNightVisionVisorBehavior;
			bHasActiveNightVisionModule = ActiveNightVisionModule != nullptr;
			Client_NotifyNightVisionStatusChanged(OldNightVisionVisorClass, NewNightVisionVisorClass);
		}
	}

	if (GetOuterAMPAModularPowerArmor()->IsLocalInstigator())
	{
		static constexpr float NightVisionInterpTime = 0.33f;
		if (ActiveNightVisionModule != nullptr)
		{
			// We have an active night vision module, apply post process settings and interpolate the blend weight
			PostProcessSettings = FPostProcessSettings{};
			ActiveNightVisionModule->ApplyPostProcessSettings(PostProcessSettings);
			
			bPostProcessEnabled = true;
			CurrentPostProcessBlendWeight = FMath::FInterpConstantTo(CurrentPostProcessBlendWeight, 1.0f, DeltaTime, NightVisionInterpTime);
		}
		else if (!bHasActiveNightVisionModule)
		{
			// We do not have an active night vision module, interpolate the post process weight down
			bPostProcessEnabled = true;
			CurrentPostProcessBlendWeight = FMath::FInterpConstantTo(CurrentPostProcessBlendWeight, 0.0f, DeltaTime, NightVisionInterpTime);
		}
		else
		{
			// We have an active night vision module that has not been replicated yet, set the blend to 100% but do not actually render post process until the module itself is replicated
			bPostProcessEnabled = false;
			CurrentPostProcessBlendWeight = 1.0f;
		}
	}
}

void UMPANightVisionSystem::Client_NotifyNightVisionStatusChanged_Implementation(TSubclassOf<UMPANightVisionVisorBehavior> OldNightVisionVisorClass, TSubclassOf<UMPANightVisionVisorBehavior> NewNightVisionVisorClass)
{
	const AFGCharacterPlayer* OwnerCharacter = GetOuterAMPAModularPowerArmor()->GetOwnerCharacter();
	if (OldNightVisionVisorClass != nullptr && NewNightVisionVisorClass == nullptr)
	{
		UAkAudioEvent* NightVisionDisabledEvent = OldNightVisionVisorClass.GetDefaultObject()->GetNightVisionDisabledSoundEffect();
		if (OwnerCharacter != nullptr && NightVisionDisabledEvent != nullptr)
		{
			UAkGameplayStatics::PostAkEventAtLocation(GetWorld(), NightVisionDisabledEvent, OwnerCharacter->GetActorLocation(), FRotator::ZeroRotator);
		}
	}
	else if (OldNightVisionVisorClass == nullptr && NewNightVisionVisorClass != nullptr)
	{
		UAkAudioEvent* NightVisionEnabledEvent = NewNightVisionVisorClass.GetDefaultObject()->GetNightVisionEnabledSoundEffect();
		if (OwnerCharacter != nullptr && NightVisionEnabledEvent != nullptr)
		{
			UAkGameplayStatics::PostAkEventAtLocation(GetWorld(), NightVisionEnabledEvent, OwnerCharacter->GetActorLocation(), FRotator::ZeroRotator);
		}
	}
}

void UMPANightVisionSystem::EndPlay()
{
	Super::EndPlay();

	if (bPostProcessVolumeRegistered)
	{
		GetWorld()->RemovePostProcessVolume(this);
		GetWorld()->OnBeginPostProcessSettings.RemoveAll(this);
		bPostProcessVolumeRegistered = false;
	}
}

void UMPANightVisionSystem::BeginPostProcessVolumes(FVector, FSceneView* SceneView)
{
	bShouldRenderPostProcessForCurrentSceneView = SceneView->PlayerIndex != INDEX_NONE && SceneView->PlayerIndex == OwnerLocalPlayerIndex;
}

bool UMPANightVisionSystem::EncompassesPoint(FVector Point, float SphereRadius, float* OutDistanceToPoint)
{
	if (OutDistanceToPoint)
	{
		*OutDistanceToPoint = 0;
	}
	return true;
}

FPostProcessVolumeProperties UMPANightVisionSystem::GetProperties() const
{
	FPostProcessVolumeProperties VolumeProperties;
	VolumeProperties.Settings = &PostProcessSettings;
	VolumeProperties.Priority = 100.0f;
	VolumeProperties.BlendRadius = 0.0f;
	VolumeProperties.BlendWeight = CurrentPostProcessBlendWeight;
	VolumeProperties.bIsEnabled = bPostProcessEnabled && bShouldRenderPostProcessForCurrentSceneView;
	VolumeProperties.bIsUnbound = true;
	return VolumeProperties;
}

#if DEBUG_POST_PROCESS_VOLUME_ENABLE
FString UMPANightVisionSystem::GetDebugName() const
{
	return TEXT("MPANightVisionSystem");
}
#endif

