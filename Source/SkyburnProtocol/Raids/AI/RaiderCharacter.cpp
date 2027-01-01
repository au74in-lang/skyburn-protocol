// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/AI/RaiderCharacter.h"
#include "Raids/AI/RaiderAIController.h"
#include "Combat/SkyburnProtocolAbilitySystemComponent.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Characters/Animation/SkyburnProtocolAnimInstance.h"
#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "Engine/SkeletalMesh.h"

ARaiderCharacter::ARaiderCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	AIControllerClass = ARaiderAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = 420.f;
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(USkyburnProtocolAnimInstance::StaticClass());

	AbilitySystem = CreateDefaultSubobject<USkyburnProtocolAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<USkyburnProtocolAttributeSet>(TEXT("AttributeSet"));
}

void ARaiderCharacter::BeginPlay()
{
	Super::BeginPlay();
	USkeletalMesh* Mannequin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (!Mannequin)
	{
		Mannequin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	}
	if (Mannequin)
	{
		GetMesh()->SetSkeletalMesh(Mannequin);
	}
	if (AbilitySystem)
	{
		AbilitySystem->InitAbilityActorInfo(this, this);
	}
	if (HasAuthority() && AttributeSet)
	{
		AttributeSet->ResetToSpawnDefaults();
		AttributeSet->SetShieldTier(1.f);
		AttributeSet->SetMaxShield(SkyburnProtocolConstants::ShieldPerBar);
		AttributeSet->SetShield(SkyburnProtocolConstants::ShieldPerBar);
	}

	if (HasAuthority() && !FindComponentByClass<USkyburnProtocolRaiderBrainComponent>())
	{
		USkyburnProtocolRaiderBrainComponent* Brain = NewObject<USkyburnProtocolRaiderBrainComponent>(this, TEXT("RaiderBrain"));
		AddInstanceComponent(Brain);
		Brain->RegisterComponent();
	}
}

void ARaiderCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARaiderCharacter, bDowned);
	DOREPLIFETIME(ARaiderCharacter, bEliminated);
}

UAbilitySystemComponent* ARaiderCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ARaiderCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || bEliminated)
	{
		return;
	}

	if (bDowned)
	{
		DownedTime += DeltaSeconds;
		if (DownedTime >= 8.f)
		{
			Eliminate();
		}
		return;
	}

	if (AttributeSet && AttributeSet->GetHealth() <= 0.f)
	{
		EnterDowned();
		return;
	}

	// Gameplay brain owns patrol, search, cover, and shooting. Pawn keeps health and downed state.
	if (!FindComponentByClass<USkyburnProtocolRaiderBrainComponent>())
	{
		UpdateCombat(DeltaSeconds);
	}
}

void ARaiderCharacter::UpdateCombat(float DeltaSeconds)
{
	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return;
	}

	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player)
	{
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Dist = ToPlayer.Size();
	if (Dist > 2500.f)
	{
		return;
	}

	AddMovementInput(ToPlayer.GetSafeNormal(), 1.f);
	SetActorRotation(ToPlayer.Rotation());

	FireCooldown -= DeltaSeconds;
	if (Dist < 1800.f && FireCooldown <= 0.f)
	{
		FireCooldown = 1.1f;
		USkyburnProtocolCombatLibrary::ApplyZonedDamage(Player, 8.f, ESkyburnProtocolHitZone::Chest, this);
	}
}

void ARaiderCharacter::EnterDowned()
{
	bDowned = true;
	DownedTime = 0.f;
	GetCharacterMovement()->DisableMovement();
	if (AttributeSet)
	{
		AttributeSet->SetHealth(1.f);
	}
}

void ARaiderCharacter::Eliminate()
{
	bEliminated = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetLifeSpan(2.f);
}
