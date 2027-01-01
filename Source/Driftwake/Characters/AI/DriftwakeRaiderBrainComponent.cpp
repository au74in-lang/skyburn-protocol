// Copyright Driftwake. All Rights Reserved.

#include "Characters/AI/DriftwakeRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/VaultTerminal.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Framework/DriftwakeGameState.h"
#include "Characters/DriftwakeCharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

UDriftwakeRaiderBrainComponent::UDriftwakeRaiderBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDriftwakeRaiderBrainComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		Home = Owner->GetActorLocation();
		PatrolTarget = Home + FVector(280.f, 0.f, 0.f);
	}
}

APawn* UDriftwakeRaiderBrainComponent::FindPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool UDriftwakeRaiderBrainComponent::HasLineOfSight(APawn* Player) const
{
	AActor* Owner = GetOwner();
	if (!Owner || !Player || !GetWorld())
	{
		return false;
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RaiderLOS), true, Owner);
	const FVector Start = Owner->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector End = Player->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return Hit.GetActor() == Player;
	}
	return true;
}

bool UDriftwakeRaiderBrainComponent::FindCover(const FVector& Threat, FVector& OutCover) const
{
	AActor* Owner = GetOwner();
	if (!Owner || !GetWorld())
	{
		return false;
	}

	const FVector Origin = Owner->GetActorLocation();
	for (int32 i = 0; i < 8; ++i)
	{
		const float Angle = i * 45.f;
		const FVector Dir = FRotator(0.f, Angle, 0.f).Vector();
		const FVector Candidate = Origin + Dir * 320.f;
		FHitResult CoverHit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RaiderCover), false, Owner);
		if (GetWorld()->LineTraceSingleByChannel(CoverHit, Candidate + FVector(0.f, 0.f, 50.f), Threat + FVector(0.f, 0.f, 50.f), ECC_Visibility, Params))
		{
			if (CoverHit.GetActor() != FindPlayer())
			{
				OutCover = Candidate;
				return true;
			}
		}
	}
	return false;
}

FVector UDriftwakeRaiderBrainComponent::FindFlank(APawn* Player) const
{
	if (!Player || !GetOwner())
	{
		return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	}
	const FVector ToPlayer = (Player->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(ToPlayer, FVector::UpVector);
	const float Sign = (PatrolIndex % 2 == 0) ? 1.f : -1.f;
	return Player->GetActorLocation() + Side * Sign * 420.f - ToPlayer * 80.f;
}

void UDriftwakeRaiderBrainComponent::DriveToward(const FVector& Dest, float Scale)
{
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	if (!Body)
	{
		return;
	}
	const FVector Delta = Dest - Body->GetActorLocation();
	if (Delta.Size2D() < 60.f)
	{
		return;
	}
	Body->AddMovementInput(Delta.GetSafeNormal2D(), Scale);
	Body->SetActorRotation(FRotator(0.f, Delta.Rotation().Yaw, 0.f));
}

void UDriftwakeRaiderBrainComponent::HearGunshot(const FVector& Location)
{
	LastKnown = Location;
	bHeardShot = true;
	SearchRemaining = 7.5f;
	if (Stance != EDriftwakeRaiderStance::Combat && Stance != EDriftwakeRaiderStance::Downed)
	{
		Stance = EDriftwakeRaiderStance::Search;
	}
}

void UDriftwakeRaiderBrainComponent::NotifyAlarm(const FVector& Location)
{
	LastKnown = Location;
	AlarmListen = 8.f;
	SearchRemaining = 10.f;
	Stance = EDriftwakeRaiderStance::Search;
}

void UDriftwakeRaiderBrainComponent::TryShoot(APawn* Player, float DeltaTime)
{
	FireCooldown -= DeltaTime;
	ARaiderCharacter* Raider = Cast<ARaiderCharacter>(GetOwner());
	if (!Raider || !Player || FireCooldown > 0.f)
	{
		return;
	}
	if (!HasLineOfSight(Player))
	{
		return;
	}
	const float Dist = FVector::Dist(Raider->GetActorLocation(), Player->GetActorLocation());
	if (Dist > 1800.f)
	{
		return;
	}

	FireCooldown = 1.05f;
	UDriftwakeCombatLibrary::ApplyZonedDamage(Player, 8.f, EDriftwakeHitZone::Chest, Raider);
}

void UDriftwakeRaiderBrainComponent::TickPatrol(float DeltaTime)
{
	(void)DeltaTime;
	DriveToward(PatrolTarget, 0.55f);
	if (GetOwner() && FVector::Dist2D(GetOwner()->GetActorLocation(), PatrolTarget) < 80.f)
	{
		++PatrolIndex;
		const float Angle = PatrolIndex * 90.f;
		PatrolTarget = Home + FRotator(0.f, Angle, 0.f).Vector() * 360.f;
	}
}

void UDriftwakeRaiderBrainComponent::TickSearch(float DeltaTime)
{
	SearchRemaining -= DeltaTime;
	DriveToward(LastKnown, 0.85f);
	if (SearchRemaining <= 0.f)
	{
		Stance = EDriftwakeRaiderStance::Patrol;
		bHeardShot = false;
	}
}

void UDriftwakeRaiderBrainComponent::TickCombat(APawn* Player, float DeltaTime)
{
	StanceTime += DeltaTime;
	if (!Player)
	{
		Stance = EDriftwakeRaiderStance::Search;
		return;
	}

	LastKnown = Player->GetActorLocation();
	const bool bLOS = HasLineOfSight(Player);
	if (!bLOS)
	{
		Stance = EDriftwakeRaiderStance::Search;
		SearchRemaining = 6.f;
		return;
	}

	if (StanceTime > 2.4f && FindCover(Player->GetActorLocation(), CoverPoint))
	{
		Stance = EDriftwakeRaiderStance::Cover;
		StanceTime = 0.f;
		return;
	}

	DriveToward(Player->GetActorLocation(), 0.7f);
	TryShoot(Player, DeltaTime);
}

void UDriftwakeRaiderBrainComponent::TickDowned(float DeltaTime)
{
	(void)DeltaTime;
	ACharacter* Body = Cast<ACharacter>(GetOwner());
	APawn* Player = FindPlayer();
	if (!Body || !Player)
	{
		return;
	}
	const FVector Away = (Body->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
	Body->AddMovementInput(Away, 0.25f);
}

void UDriftwakeRaiderBrainComponent::MaybeReinforce()
{
	if (!GetWorld() || AlarmListen <= 0.f)
	{
		return;
	}

	TArray<AActor*> Vaults;
	UGameplayStatics::GetAllActorsOfClass(this, AVaultTerminal::StaticClass(), Vaults);
	for (AActor* Actor : Vaults)
	{
		if (AVaultTerminal* Vault = Cast<AVaultTerminal>(Actor))
		{
			if (Vault->IsAlarmActive())
			{
				NotifyAlarm(Vault->GetActorLocation());
				return;
			}
		}
	}
}

void UDriftwakeRaiderBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ARaiderCharacter* Raider = Cast<ARaiderCharacter>(GetOwner());
	if (!Raider || !Raider->HasAuthority() || Raider->IsEliminated())
	{
		return;
	}

	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return;
	}

	AlarmListen = FMath::Max(0.f, AlarmListen - DeltaTime);
	MaybeReinforce();

	if (Raider->IsDowned())
	{
		Stance = EDriftwakeRaiderStance::Downed;
		TickDowned(DeltaTime);
		return;
	}

	APawn* Player = FindPlayer();
	const float Dist = Player ? FVector::Dist(Raider->GetActorLocation(), Player->GetActorLocation()) : 99999.f;
	const bool bSee = Player && Dist < 2200.f && HasLineOfSight(Player);

	if (bSee)
	{
		if (Stance != EDriftwakeRaiderStance::Cover && Stance != EDriftwakeRaiderStance::Flank)
		{
			Stance = EDriftwakeRaiderStance::Combat;
		}
	}
	else if (bHeardShot && Stance == EDriftwakeRaiderStance::Patrol)
	{
		Stance = EDriftwakeRaiderStance::Search;
	}

	switch (Stance)
	{
	case EDriftwakeRaiderStance::Cover:
		DriveToward(CoverPoint, 1.f);
		TryShoot(Player, DeltaTime);
		StanceTime += DeltaTime;
		if (StanceTime > 1.8f)
		{
			Stance = EDriftwakeRaiderStance::Flank;
			StanceTime = 0.f;
		}
		break;
	case EDriftwakeRaiderStance::Flank:
		if (Player)
		{
			DriveToward(FindFlank(Player), 0.95f);
			TryShoot(Player, DeltaTime);
		}
		StanceTime += DeltaTime;
		if (StanceTime > 2.2f)
		{
			Stance = bSee ? EDriftwakeRaiderStance::Combat : EDriftwakeRaiderStance::Search;
			StanceTime = 0.f;
		}
		break;
	case EDriftwakeRaiderStance::Combat:
		TickCombat(Player, DeltaTime);
		break;
	case EDriftwakeRaiderStance::Search:
		TickSearch(DeltaTime);
		if (bSee)
		{
			Stance = EDriftwakeRaiderStance::Combat;
		}
		break;
	case EDriftwakeRaiderStance::Downed:
		TickDowned(DeltaTime);
		break;
	case EDriftwakeRaiderStance::Patrol:
	default:
		TickPatrol(DeltaTime);
		break;
	}
}
