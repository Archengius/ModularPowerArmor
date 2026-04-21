// See LICENSE.txt for licensing information

#include "MPAModularPowerArmor.h"
#include "CharacterDamageEventCache.h"
#include "FGBuildableConveyorBelt.h"
#include "FGCharacterPlayer.h"
#include "FGJumpingStilts.h"
#include "MPAArmorModuleDescriptor.h"
#include "MPAGameplayTags.h"
#include "MPAPowerArmorBehavior.h"
#include "NativeHookManager.h"
#include "UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/Interface_ActorSubobject.h"

AMPAModularPowerArmor::AMPAModularPowerArmor()
{
	mEquipmentSlot = EEquipmentSlot::ES_BODY;
	bReplicateUsingRegisteredSubObjectList = true;
}

void AMPAModularPowerArmor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ArmorBehaviors);
}

void AMPAModularPowerArmor::BeginPlay()
{
	Super::BeginPlay();
	
	for (int32 PowerArmorBehaviorIndex = 0; PowerArmorBehaviorIndex < ArmorBehaviors.Num(); PowerArmorBehaviorIndex++)
	{
		UMPAPowerArmorBehavior* PowerArmorBehavior = ArmorBehaviors[PowerArmorBehaviorIndex];
		if (PowerArmorBehavior != nullptr)
		{
			PowerArmorBehavior->BeginPlay();
		}
	}
}

void AMPAModularPowerArmor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (GetOwnerCharacter() != nullptr)
	{
		TArray<UMPAPowerArmorBehavior*> PowerArmorBehaviors = GetArmorBehaviors();
		Algo::StableSort(PowerArmorBehaviors, [](const UMPAPowerArmorBehavior* A, const UMPAPowerArmorBehavior* B)
		{
			return A->GetTickOrder() < B->GetTickOrder();
		});

		for (UMPAPowerArmorBehavior* PowerArmorBehavior : PowerArmorBehaviors)
		{
			if (PowerArmorBehavior != nullptr)
			{
				PowerArmorBehavior->Tick(DeltaSeconds);
			}
		}

		if (HasAuthority())
		{
			ProcessDirtyArmorBehaviors();
		}
	}
}

void AMPAModularPowerArmor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetArmorBehaviors())
	{
		if (PowerArmorBehavior != nullptr)
		{
			PowerArmorBehavior->EndPlay();
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AMPAModularPowerArmor::PostLoadGame_Implementation(const int32 SaveVersion, const int32 GameVersion)
{
	Super::PostLoadGame_Implementation(SaveVersion, GameVersion);
	
	// Sanitize armor behaviors and register them as replicated subobjects
	ArmorBehaviors.Remove(nullptr);
	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetArmorBehaviors())
	{
		AddReplicatedSubObject(PowerArmorBehavior);
	}
}

void AMPAModularPowerArmor::LoadFromItemState_Implementation(const FFGDynamicStruct& ItemState)
{
	DestroyArmorBehaviors();
	
	if (const FMPAPowerArmorItemState* PowerArmorItemState = ItemState.GetValuePtr<FMPAPowerArmorItemState>())
	{
		PowerArmorGrid.Elements = PowerArmorItemState->Elements;
	}
	InitializeArmorBehaviors();
}

FFGDynamicStruct AMPAModularPowerArmor::SaveToItemState_Implementation() const
{
	FMPAPowerArmorItemState PowerArmorItemState{};
	PowerArmorItemState.Elements = PowerArmorGrid.Elements;
	return FFGDynamicStruct{ PowerArmorItemState };
}

AFGCharacterPlayer* AMPAModularPowerArmor::GetOwnerCharacter() const
{
	return GetOwner<AFGCharacterPlayer>();
}

AFGPlayerController* AMPAModularPowerArmor::GetOwnerPlayerController() const
{
	if (const AFGCharacterPlayer* OwnerCharacter = GetOwnerCharacter())
	{
		return OwnerCharacter->FindWaywardPlayerController();
	}
	return nullptr;
}

UMPAPowerArmorBehavior* AMPAModularPowerArmor::FindArmorBehaviorByClass(TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass) const
{
	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetArmorBehaviors())
	{
		if (PowerArmorBehavior != nullptr && PowerArmorBehavior->IsA(ArmorBehaviorClass))
		{
			return PowerArmorBehavior;
		}
	}
	return nullptr;
}

UMPAPowerArmorBehavior* AMPAModularPowerArmor::CreateDynamicArmorBehavior(const TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass)
{
	if (HasAuthority())
	{
		UMPAPowerArmorBehavior* NewPowerArmorBehavior = NewObject<UMPAPowerArmorBehavior>(this, ArmorBehaviorClass);
		fgcheck(NewPowerArmorBehavior);

		ArmorBehaviors.Add(NewPowerArmorBehavior);
		AddReplicatedSubObject(NewPowerArmorBehavior);
	
		NewPowerArmorBehavior->Initialize(FFGDynamicStruct{});
		if (!bIsBulkDispatchingBeginPlay && HasActorBegunPlay())
		{
			NewPowerArmorBehavior->BeginPlay();
		}
		return NewPowerArmorBehavior;
	}
	return nullptr;
}

UMPAPowerArmorBehavior* AMPAModularPowerArmor::FindOrCreateDynamicArmorBehavior(const TSubclassOf<UMPAPowerArmorBehavior> ArmorBehaviorClass)
{
	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetArmorBehaviors())
	{
		if (PowerArmorBehavior != nullptr && !PowerArmorBehavior->GetGridElementGuid().IsValid() && PowerArmorBehavior->IsA(ArmorBehaviorClass))
		{
			return PowerArmorBehavior;
		}
	}
	return CreateDynamicArmorBehavior(ArmorBehaviorClass);
}

void AMPAModularPowerArmor::NotifyBehaviorItemStateChanged(UMPAPowerArmorBehavior* PowerArmorBehavior)
{
	if (PowerArmorBehavior && PowerArmorBehavior->GetGridElementGuid().IsValid())
	{
		DirtyArmorBehaviors.AddUnique(PowerArmorBehavior);
	}
}

float AMPAModularPowerArmor::AdjustDamage_Implementation(const float DamageAmount, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	TArray<UMPAPowerArmorBehavior*> AllPowerArmorBehaviors = GetArmorBehaviors();
	AllPowerArmorBehaviors.Remove(nullptr);
	
	Algo::StableSort(AllPowerArmorBehaviors, [](const UMPAPowerArmorBehavior* A, const UMPAPowerArmorBehavior* B)
	{
		return A->GetAdjustDamagePriority() > B->GetAdjustDamagePriority();
	});
	
	const FDamageEvent* DamageEvent = FCharacterDamageEventCache::GetCurrentDamageEvent(GetOwnerCharacter());
	float ResultDamageAmount = DamageAmount;
	for (int32 PowerArmorBehaviorIndex = 0; PowerArmorBehaviorIndex < AllPowerArmorBehaviors.Num() && ResultDamageAmount > 0.0f; PowerArmorBehaviorIndex++)
	{
		ResultDamageAmount = AllPowerArmorBehaviors[PowerArmorBehaviorIndex]->AdjustDamage(ResultDamageAmount, DamageType, InstigatedBy, DamageCauser, DamageEvent);
	}
	return ResultDamageAmount;
}

float AMPAModularPowerArmor::GetCurrentAttributeValue(const FGameplayTag& Attribute) const
{
	float ResultAttributeValue{0.0f};
	if (const TArray<FMPADynamicAttributeModifier>* AttributeModifiers = ArmorAttributes.Find(Attribute))
	{
		for (const FMPADynamicAttributeModifier& AttributeModifier : *AttributeModifiers)
		{
			ResultAttributeValue += AttributeModifier.AddedValue;
		}
	}
	return ResultAttributeValue;
}

void AMPAModularPowerArmor::AddOrUpdateAttributeModifier(const FGameplayTag& Attribute, const FMPADynamicAttributeModifier& AttributeModifier)
{
	TArray<FMPADynamicAttributeModifier>& AttributeModifiers = ArmorAttributes.FindOrAdd(Attribute);
	
	FMPADynamicAttributeModifier* ResultAttributeModifier = AttributeModifiers.FindByPredicate([&](const FMPADynamicAttributeModifier& DynamicAttributeModifier)
	{
		return DynamicAttributeModifier.AttributeModifierName == AttributeModifier.AttributeModifierName;
	});
	if (ResultAttributeModifier == nullptr)
	{
		ResultAttributeModifier = &AttributeModifiers.AddDefaulted_GetRef();
	}
	*ResultAttributeModifier = AttributeModifier;
}

void AMPAModularPowerArmor::RemoveAttributeModifier(const FGameplayTag& Attribute, const FName AttributeModifiedName)
{
	if (TArray<FMPADynamicAttributeModifier>* AttributeModifiers = ArmorAttributes.Find(Attribute))
	{
		AttributeModifiers->RemoveAll([&](const FMPADynamicAttributeModifier& DynamicAttributeModifier)
		{
			return DynamicAttributeModifier.AttributeModifierName == AttributeModifiedName;
		});
	}
}

void AMPAModularPowerArmor::DestroyArmorBehaviors()
{
	for (UMPAPowerArmorBehavior* PowerArmorBehavior : GetArmorBehaviors())
	{
		if (PowerArmorBehavior != nullptr)
		{
			if (HasActorBegunPlay())
			{
				PowerArmorBehavior->EndPlay();
			}
			RemoveReplicatedSubObject(PowerArmorBehavior);
		}
	}
	ArmorBehaviors.Empty();
	DirtyArmorBehaviors.Empty();
}

void AMPAModularPowerArmor::InitializeArmorBehaviors()
{
	TGuardValue<bool> ScopedBulkDispatchBeginPlay(bIsBulkDispatchingBeginPlay, true);

	for (const FMPAPowerArmorGridElementState& PowerArmorGridElement : PowerArmorGrid.Elements)
	{
		if (PowerArmorGridElement.Type)
		{
			TSubclassOf<UMPAPowerArmorBehavior> PowerArmorBehaviorClass = UMPAArmorModuleDescriptor::GetArmorBehavior(PowerArmorGridElement.Type);
			if (PowerArmorBehaviorClass)
			{
				UMPAPowerArmorBehavior* NewPowerArmorBehavior = NewObject<UMPAPowerArmorBehavior>(this, PowerArmorBehaviorClass);
				fgcheck(NewPowerArmorBehavior);
				NewPowerArmorBehavior->SetGridElementGuid(PowerArmorGridElement.ElementGuid);
				
				ArmorBehaviors.Add(NewPowerArmorBehavior);
				AddReplicatedSubObject(NewPowerArmorBehavior);
	
				NewPowerArmorBehavior->Initialize(PowerArmorGridElement.TypeSpecificData);
			}
		}
	}

	for (int32 PowerArmorBehaviorIndex = 0; PowerArmorBehaviorIndex < ArmorBehaviors.Num(); PowerArmorBehaviorIndex++)
	{
		if (HasActorBegunPlay())
		{
			ArmorBehaviors[PowerArmorBehaviorIndex]->BeginPlay();
		}
	}
}

void AMPAModularPowerArmor::ProcessDirtyArmorBehaviors()
{
	for (const UMPAPowerArmorBehavior* PowerArmorBehavior : DirtyArmorBehaviors)
	{
		if (PowerArmorBehavior != nullptr && PowerArmorBehavior->GetGridElementGuid().IsValid())
		{
			FMPAPowerArmorGridElementState* OwnerElementState = PowerArmorGrid.Elements.FindByPredicate([&](const FMPAPowerArmorGridElementState& GridElementState)
			{
				return GridElementState.ElementGuid == PowerArmorBehavior->GetGridElementGuid();
			});
			if (OwnerElementState != nullptr)
			{
				OwnerElementState->TypeSpecificData = PowerArmorBehavior->SerializeToItemState();
			}
		}
	}
	DirtyArmorBehaviors.Empty();
}

void AMPAModularPowerArmor::OnRep_ArmorBehaviors()
{
	ClientArmorBehaviors.SetNum(FMath::Max(ArmorBehaviors.Num(), ClientArmorBehaviors.Num()));

	for ( int32 ArmorBehaviorIndex = 0; ArmorBehaviorIndex < ClientArmorBehaviors.Num(); ArmorBehaviorIndex++ )
	{
		UMPAPowerArmorBehavior* LastArmorBehavior = ClientArmorBehaviors[ArmorBehaviorIndex].Get(true);
		UMPAPowerArmorBehavior* CurrentArmorBehavior = ArmorBehaviors.IsValidIndex(ArmorBehaviorIndex) ? ArmorBehaviors[ArmorBehaviorIndex] : nullptr;

		if (CurrentArmorBehavior != LastArmorBehavior)
		{
			if (LastArmorBehavior != nullptr && HasActorBegunPlay())
			{
				LastArmorBehavior->EndPlay();
			}
			if (CurrentArmorBehavior != nullptr && HasActorBegunPlay())
			{
				CurrentArmorBehavior->BeginPlay();
			}
			ClientArmorBehaviors[ArmorBehaviorIndex] = CurrentArmorBehavior;
		}
	}

	ClientArmorBehaviors.SetNum(ArmorBehaviors.Num());
}

AMPAModularPowerArmor* AMPAModularPowerArmor::GetModularPowerArmor(const AFGCharacterPlayer* PlayerCharacter)
{
	if (PlayerCharacter)
	{
		return Cast<AMPAModularPowerArmor>(PlayerCharacter->GetEquipmentInSlot(EEquipmentSlot::ES_BODY));
	}
	return nullptr;
}

void AMPAModularPowerArmor::BindGlobalDelegates()
{
	SUBSCRIBE_UOBJECT_METHOD(UFGCharacterMovementComponent, UFGCharacterMovementComponent::GetMaxSpeed, [](auto& CallScope, const UFGCharacterMovementComponent* MovementComponent)
	{
		const AFGCharacterPlayer* CharacterPlayer = Cast<AFGCharacterPlayer>(MovementComponent->GetCharacterOwner());
		if (const AMPAModularPowerArmor* ModularPowerArmor = GetModularPowerArmor(CharacterPlayer))
		{
			if ((MovementComponent->MovementMode == MOVE_Walking || MovementComponent->MovementMode == MOVE_Falling) && !MovementComponent->IsSliding())
			{
				const float BaseMovementSpeed = MovementComponent->GetIsSprinting() ? MovementComponent->mMaxSprintSpeed : (MovementComponent->MovementMode == MOVE_Walking &&
					MovementComponent->IsCrouching() ? MovementComponent->MaxWalkSpeedCrouched : MovementComponent->MaxWalkSpeed);
				const float BonusMovementSpeed = BaseMovementSpeed * ModularPowerArmor->GetCurrentAttributeValue(MPAGameplayTags::Attributes::WalkMovementSpeed);
				if (BonusMovementSpeed > 0.0f)
				{
					const float CurrentMovementSpeed = CallScope(MovementComponent);
					CallScope.Override(CurrentMovementSpeed + BonusMovementSpeed);
				}
			}
		}
	});

	SUBSCRIBE_UOBJECT_METHOD(UFGCharacterMovementComponent, UFGCharacterMovementComponent::GetMaxJumpZVelocity, [](auto& CallScope, const UFGCharacterMovementComponent* MovementComponent)
	{
		const AFGCharacterPlayer* CharacterPlayer = Cast<AFGCharacterPlayer>(MovementComponent->GetCharacterOwner());
		if (const AMPAModularPowerArmor* ModularPowerArmor = GetModularPowerArmor(CharacterPlayer))
		{
			const float BaseJumpHeight = MovementComponent->JumpZVelocity;
			float BonusJumpHeight = BaseJumpHeight * ModularPowerArmor->GetCurrentAttributeValue(MPAGameplayTags::Attributes::JumpHeight);
			if (BonusJumpHeight > 0.0f)
			{
				// Hack, because FG applies jumping stilts jump height adjustment in DoJump instead of GetMaxJumpZVelocity, we have to negate its application here for bonus component of jump height
				if (AFGJumpingStilts* JumpingStilts = Cast<AFGJumpingStilts>(CharacterPlayer->GetEquipmentInSlot(EEquipmentSlot::ES_LEGS)))
				{
					const float AdjustedBonusJumpHeight = JumpingStilts->GetAdjustedZJumpSpeed(BonusJumpHeight);
					if (AdjustedBonusJumpHeight > 0.0f)
					{
						const float JumpHeightAdjustment = AdjustedBonusJumpHeight / BonusJumpHeight;
						BonusJumpHeight /= JumpHeightAdjustment;
					}
				}
				const float CurrentJumpHeight = CallScope(MovementComponent);
				CallScope.Override(CurrentJumpHeight + BonusJumpHeight);
			}
		}
	});

	SUBSCRIBE_UOBJECT_METHOD(AFGBuildableConveyorBelt, AFGBuildableConveyorBelt::GetVelocityForBase, [](auto& CallScope, const AFGBuildableConveyorBelt* ConveyorBelt, AActor* BasedActor, UPrimitiveComponent* MovementBase)
	{
		const AFGCharacterPlayer* CharacterPlayer = Cast<AFGCharacterPlayer>(BasedActor);
		if (const AMPAModularPowerArmor* ModularPowerArmor = GetModularPowerArmor(CharacterPlayer))
		{
			const float ConveyorBeltVelocityScale = FMath::Max(1.0f - ModularPowerArmor->GetCurrentAttributeValue(MPAGameplayTags::Attributes::ConveyorBeltImmunity), 0.0f);
			if (ConveyorBeltVelocityScale != 1.0f)
			{
				const FVector BaseMovementVelocity = CallScope(ConveyorBelt, BasedActor, MovementBase);
				CallScope.Override(BaseMovementVelocity * ConveyorBeltVelocityScale);
			}
		}
	});
}
