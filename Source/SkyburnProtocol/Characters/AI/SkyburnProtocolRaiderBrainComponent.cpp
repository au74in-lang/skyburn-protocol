// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/VaultTerminal.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

USkyburnProtocolRaiderBrainComponent::USkyburnProtocolRaiderBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void USkyburnProtocolRaiderBrainComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		Home = Owner->GetActorLocation();
		PatrolTarget = Home + FVector(280.f, 0.f, 0.f);
	}
}

APawn* USkyburnProtocolRaiderBrainComponent::FindPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool USkyburnProtocolRaiderBrainComponent::HasLineOfSight(APawn* Player) const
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

bool USkyburnProtocolRaiderBrainComponent::FindCover(const FVector& Threat, FVector& OutCover) const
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

FVector USkyburnProtocolRaiderBrainComponent::FindFlank(APawn* Player) const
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

void USkyburnProtocolRaiderBrainComponent::DriveToward(const FVector& Dest, float Scale)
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

void USkyburnProtocolRaiderBrainComponent::HearGunshot(const FVector& Location)
{
	LastKnown = Location;
	bHeardShot = true;
	SearchRemaining = 7.5f;
	if (Stance != ESkyburnProtocolRaiderStance::Combat && Stance != ESkyburnProtocolRaiderStance::Downed)
	{
		Stance = ESkyburnProtocolRaiderStance::Search;
	}
}

void USkyburnProtocolRaiderBrainComponent::NotifyAlarm(const FVector& Location)
{
	LastKnown = Location;
	AlarmListen = 8.f;
	SearchRemaining = 10.f;
	Stance = ESkyburnProtocolRaiderStance::Search;
}

void USkyburnProtocolRaiderBrainComponent::TryShoot(APawn* Player, float DeltaTime)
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
	USkyburnProtocolCombatLibrary::ApplyZonedDamage(Player, 8.f, ESkyburnProtocolHitZone::Chest, Raider);
}

void USkyburnProtocolRaiderBrainComponent::TickPatrol(float DeltaTime)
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

void USkyburnProtocolRaiderBrainComponent::TickSearch(float DeltaTime)
{
	SearchRemaining -= DeltaTime;
	DriveToward(LastKnown, 0.85f);
	if (SearchRemaining <= 0.f)
	{
		Stance = ESkyburnProtocolRaiderStance::Patrol;
		bHeardShot = false;
	}
}

void USkyburnProtocolRaiderBrainComponent::TickCombat(APawn* Player, float DeltaTime)
{
	StanceTime += DeltaTime;
	if (!Player)
	{
		Stance = ESkyburnProtocolRaiderStance::Search;
		return;
	}

	LastKnown = Player->GetActorLocation();
	const bool bLOS = HasLineOfSight(Player);
	if (!bLOS)
	{
		Stance = ESkyburnProtocolRaiderStance::Search;
		SearchRemaining = 6.f;
		return;
	}

	if (StanceTime > 2.4f && FindCover(Player->GetActorLocation(), CoverPoint))
	{
		Stance = ESkyburnProtocolRaiderStance::Cover;
		StanceTime = 0.f;
		return;
	}

	DriveToward(Player->GetActorLocation(), 0.7f);
	TryShoot(Player, DeltaTime);
}

void USkyburnProtocolRaiderBrainComponent::TickDowned(float DeltaTime)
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

void USkyburnProtocolRaiderBrainComponent::MaybeReinforce()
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

void USkyburnProtocolRaiderBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ARaiderCharacter* Raider = Cast<ARaiderCharacter>(GetOwner());
	if (!Raider || !Raider->HasAuthority() || Raider->IsEliminated())
	{
		return;
	}

	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return;
	}

	AlarmListen = FMath::Max(0.f, AlarmListen - DeltaTime);
	MaybeReinforce();

	if (Raider->IsDowned())
	{
		Stance = ESkyburnProtocolRaiderStance::Downed;
		TickDowned(DeltaTime);
		return;
	}

	APawn* Player = FindPlayer();
	const float Dist = Player ? FVector::Dist(Raider->GetActorLocation(), Player->GetActorLocation()) : 99999.f;
	const bool bSee = Player && Dist < 2200.f && HasLineOfSight(Player);

	if (bSee)
	{
		if (Stance != ESkyburnProtocolRaiderStance::Cover && Stance != ESkyburnProtocolRaiderStance::Flank)
		{
			Stance = ESkyburnProtocolRaiderStance::Combat;
		}
	}
	else if (bHeardShot && Stance == ESkyburnProtocolRaiderStance::Patrol)
	{
		Stance = ESkyburnProtocolRaiderStance::Search;
	}

	switch (Stance)
	{
	case ESkyburnProtocolRaiderStance::Cover:
		DriveToward(CoverPoint, 1.f);
		TryShoot(Player, DeltaTime);
		StanceTime += DeltaTime;
		if (StanceTime > 1.8f)
		{
			Stance = ESkyburnProtocolRaiderStance::Flank;
			StanceTime = 0.f;
		}
		break;
	case ESkyburnProtocolRaiderStance::Flank:
		if (Player)
		{
			DriveToward(FindFlank(Player), 0.95f);
			TryShoot(Player, DeltaTime);
		}
		StanceTime += DeltaTime;
		if (StanceTime > 2.2f)
		{
			Stance = bSee ? ESkyburnProtocolRaiderStance::Combat : ESkyburnProtocolRaiderStance::Search;
			StanceTime = 0.f;
		}
		break;
	case ESkyburnProtocolRaiderStance::Combat:
		TickCombat(Player, DeltaTime);
		break;
	case ESkyburnProtocolRaiderStance::Search:
		TickSearch(DeltaTime);
		if (bSee)
		{
			Stance = ESkyburnProtocolRaiderStance::Combat;
		}
		break;
	case ESkyburnProtocolRaiderStance::Downed:
		TickDowned(DeltaTime);
		break;
	case ESkyburnProtocolRaiderStance::Patrol:
	default:
		TickPatrol(DeltaTime);
		break;
	}
}
