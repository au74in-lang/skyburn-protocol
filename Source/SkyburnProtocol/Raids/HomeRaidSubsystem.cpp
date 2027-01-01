// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/HomeRaidSubsystem.h"
#include "Raids/HomeRaidStateActor.h"
#include "Raids/HomeRaidBeacon.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UHomeRaidSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_Client)
	{
		if (const ASkyburnProtocolGameState* GS = InWorld.GetGameState<ASkyburnProtocolGameState>())
		{
			if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Homestead)
			{
				EnsureStateActor();
			}
		}
	}
}

void UHomeRaidSubsystem::EnsureStateActor()
{
	if (FindStateActor())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	StateActor = World->SpawnActor<AHomeRaidStateActor>(AHomeRaidStateActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (StateActor.IsValid())
	{
		StateActor->SetDefenseLevel(CachedDefenseLevel);
	}

	TArray<AActor*> ExistingBeacons;
	UGameplayStatics::GetAllActorsOfClass(World, AHomeRaidBeacon::StaticClass(), ExistingBeacons);
	if (ExistingBeacons.Num() == 0)
	{
		World->SpawnActor<AHomeRaidBeacon>(AHomeRaidBeacon::StaticClass(), FVector(250.f, -350.f, 80.f), FRotator::ZeroRotator, Params);
	}
}

AHomeRaidStateActor* UHomeRaidSubsystem::FindStateActor() const
{
	if (StateActor.IsValid())
	{
		return StateActor.Get();
	}

	TArray<AActor*> Found;
	if (!GetWorld())
	{
		return nullptr;
	}
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AHomeRaidStateActor::StaticClass(), Found);
	return Found.Num() > 0 ? Cast<AHomeRaidStateActor>(Found[0]) : nullptr;
}

void UHomeRaidSubsystem::SetDefenseLevel(int32 DefenseLevel)
{
	CachedDefenseLevel = FMath::Clamp(DefenseLevel, 0, 3);
	EnsureStateActor();
	if (AHomeRaidStateActor* State = FindStateActor())
	{
		State->SetDefenseLevel(CachedDefenseLevel);
	}
}

bool UHomeRaidSubsystem::IsHomeUnderAttack() const
{
	if (const AHomeRaidStateActor* State = FindStateActor())
	{
		return State->IsUnderAttack();
	}
	return false;
}

int32 UHomeRaidSubsystem::GetRaiderCountForDefense() const
{
	const int32 Defense = FindStateActor() ? FindStateActor()->GetDefenseLevel() : CachedDefenseLevel;
	return FMath::Max(2, 6 - Defense);
}

float UHomeRaidSubsystem::GetTurretDamage(int32 DefenseResearchRank) const
{
	return 8.f + static_cast<float>(FMath::Max(0, DefenseResearchRank)) * 3.5f;
}

void UHomeRaidSubsystem::StartHomeRaid()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	EnsureStateActor();
	if (AHomeRaidStateActor* State = FindStateActor())
	{
		if (State->IsUnderAttack())
		{
			return;
		}
		State->SetUnderAttack(true);
	}

	if (ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Homestead under attack")));
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const int32 Count = GetRaiderCountForDefense();
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Loc(900.f + i * 180.f, (i % 2 == 0) ? 500.f : -500.f, 120.f);
		World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params);
	}
}

void UHomeRaidSubsystem::EndHomeRaid(bool bDefendersWon)
{
	if (AHomeRaidStateActor* State = FindStateActor())
	{
		State->SetUnderAttack(false);
	}

	if (ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		GS->BroadcastEvent(FText::FromString(bDefendersWon ? TEXT("Homestead held") : TEXT("Homestead raid ended")));
	}
}
