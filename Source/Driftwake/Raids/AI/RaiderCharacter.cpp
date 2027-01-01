// Copyright Driftwake. All Rights Reserved.

#include "Raids/AI/RaiderCharacter.h"
#include "Raids/AI/RaiderAIController.h"
#include "Combat/DriftwakeAbilitySystemComponent.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Framework/DriftwakeGameState.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Core/DriftwakeTypes.h"
#include "Characters/Animation/DriftwakeAnimInstance.h"
#include "Characters/AI/DriftwakeRaiderBrainComponent.h"
#include "Engine/SkeletalMesh.h"

ARaiderCharacter::ARaiderCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	AIControllerClass = ARaiderAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(DriftwakeConstants::CharacterCapsuleRadius, DriftwakeConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = 420.f;
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -DriftwakeConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(UDriftwakeAnimInstance::StaticClass());

	AbilitySystem = CreateDefaultSubobject<UDriftwakeAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UDriftwakeAttributeSet>(TEXT("AttributeSet"));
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
		AttributeSet->SetMaxShield(DriftwakeConstants::ShieldPerBar);
		AttributeSet->SetShield(DriftwakeConstants::ShieldPerBar);
	}

	if (HasAuthority() && !FindComponentByClass<UDriftwakeRaiderBrainComponent>())
	{
		UDriftwakeRaiderBrainComponent* Brain = NewObject<UDriftwakeRaiderBrainComponent>(this, TEXT("RaiderBrain"));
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
	if (!FindComponentByClass<UDriftwakeRaiderBrainComponent>())
	{
		UpdateCombat(DeltaSeconds);
	}
}

void ARaiderCharacter::UpdateCombat(float DeltaSeconds)
{
	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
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
		UDriftwakeCombatLibrary::ApplyZonedDamage(Player, 8.f, EDriftwakeHitZone::Chest, this);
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
