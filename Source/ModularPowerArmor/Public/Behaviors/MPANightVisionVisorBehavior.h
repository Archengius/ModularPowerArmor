// See LICENSE.txt for licensing information

#pragma once

#include "CoreMinimal.h"
#include "MPABasicPowerSinkBehavior.h"
#include "Engine/Scene.h"
#include "Interfaces/Interface_PostProcessVolume.h"
#include "MPANightVisionVisorBehavior.generated.h"

class UPostProcessComponent;

UCLASS()
class MODULARPOWERARMOR_API UMPANightVisionVisorBehavior : public UMPABasicPowerSinkBehavior
{
	GENERATED_BODY()
public:
	UMPANightVisionVisorBehavior();

	// Begin UMPABasicPowerSinkBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void BeginPlay() override;
	// End UMPABasicPowerSinkBehavior interface

	// Begin IMPAArmorPowerSinkInterface
	virtual int32 GetChargingPriority() const override { return MPAArmorPowerSinkChargingPriorities::NightVision; }
	// End IMPAArmorPowerSinkInterface

	virtual bool ConsumeActivationEnergy(float DeltaTime);
	virtual void ApplyPostProcessSettings(FPostProcessSettings& PostProcessSettings);

	UAkAudioEvent* GetNightVisionEnabledSoundEffect() const;
	UAkAudioEvent* GetNightVisionDisabledSoundEffect() const;
protected:
	void OnAmbientCubemapStreamingComplete();
	
	/** Power consumption when enabled, in MW/s */
	UPROPERTY(EditAnywhere, Category = "Night Vision Visor")
	float PowerConsumption{100.0f};
	
	/** Ambient cubemap to set for the post process */
	UPROPERTY(EditAnywhere, Category = "Night Vision Visor")
	TSoftObjectPtr<UTextureCube> AmbientCubemap;
	
	/** Intensity of the ambient cubemap */
	UPROPERTY(EditAnywhere, Category = "Night Vision Visor")
	float AmbientCubemapIntensity{1.0f};
	
	/** Tint color for the cubemap */
	UPROPERTY(EditAnywhere, Category = "Night Vision Visor")
	FLinearColor AmbientCubemapTint{FLinearColor::White};

	/** Sound event played when night vision is enabled */
	UPROPERTY(EditDefaultsOnly, Category = "Night Vision Visor")
	TSoftObjectPtr<UAkAudioEvent> NightVisionEnabledSoundEvent;

	/** Sound event played when night vision is disabled */
	UPROPERTY(EditDefaultsOnly, Category = "Night Vision Visor")
	TSoftObjectPtr<UAkAudioEvent> NightVisionDisabledSoundEvent;

	UPROPERTY(Transient)
	TObjectPtr<UTextureCube> StreamedAmbientCubemap;
};

UCLASS(NotBlueprintable)
class MODULARPOWERARMOR_API UMPANightVisionSystem : public UMPANightVisionVisorBehavior, public IInterface_PostProcessVolume
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Begin UMPABasicPowerSinkBehavior interface
	virtual void Initialize(const FFGDynamicStruct& ItemState) override;
	virtual void BeginPlay() override;
	virtual int32 GetTickOrder() const override { return MPAArmorBehaviorTickGroups::PostDefault; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay() override;
	// End UMPABasicPowerSinkBehavior interface
	
	// Begin IInterface_PostProcessVolume
	virtual bool EncompassesPoint(FVector Point, float SphereRadius, float* OutDistanceToPoint) override;
	virtual FPostProcessVolumeProperties GetProperties() const override;
#if DEBUG_POST_PROCESS_VOLUME_ENABLE
	virtual FString GetDebugName() const override;
#endif
	// End IInterface_PostProcessVolume
protected:
	void BeginPostProcessVolumes(FVector ViewLocation, FSceneView* SceneView);

	UFUNCTION(Client, Unreliable)
	void Client_NotifyNightVisionStatusChanged(TSubclassOf<UMPANightVisionVisorBehavior> OldNightVisionVisorClass, TSubclassOf<UMPANightVisionVisorBehavior> NewNightVisionVisorClass);

	/** Currently active night vision module */
	UPROPERTY(SaveGame, Replicated)
	TObjectPtr<UMPANightVisionVisorBehavior> ActiveNightVisionModule;
	
	/** True if we have an active night vision module. This is used on the client to avoid blending for initial replication */
	UPROPERTY(SaveGame, Replicated)
	bool bHasActiveNightVisionModule{false};

	UPROPERTY()
	FPostProcessSettings PostProcessSettings;
	
	float CurrentPostProcessBlendWeight{0.0f};
	bool bPostProcessEnabled{false};
	bool bPostProcessVolumeRegistered{false};
	int32 OwnerLocalPlayerIndex{INDEX_NONE};
	bool bShouldRenderPostProcessForCurrentSceneView{false};
};
