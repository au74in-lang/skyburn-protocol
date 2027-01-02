// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenWorldSubsystem.h"
#include "Loot/HavenCasinoActor.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenQuestStateComponent.h"
#include "Haven/HavenStationSpawner.h"
#include "Haven/HavenWalletComponent.h"
#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

bool UHavenWorldSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		return World->IsGameWorld();
	}
	return false;
}

bool UHavenWorldSubsystem::IsHavenWorld(const UWorld* World)
{
	if (!World)
	{
		return false;
	}
	if (const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Haven)
		{
			return true;
		}
	}
	const FString MapName = World->GetMapName();
	return MapName.Contains(TEXT("Haven"));
}

void UHavenWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (IsHavenWorld(&InWorld))
	{
		EnsureSpawner();
		for (TActorIterator<AHavenCasinoActor> It(&InWorld); It; ++It)
		{
			if (AHavenCasinoActor* Legacy = *It)
			{
				Legacy->SetActorHiddenInGame(true);
				Legacy->SetActorEnableCollision(false);
				Legacy->SetActorTickEnabled(false);
			}
		}
	}
}

void UHavenWorldSubsystem::EnsureSpawner()
{
	UWorld* World = GetWorld();
	if (!World || !World->GetAuthGameMode())
	{
		return;
	}
	for (TActorIterator<AHavenStationSpawner> It(World); It; ++It)
	{
		bSpawned = true;
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AHavenStationSpawner* Spawner = World->SpawnActor<AHavenStationSpawner>(AHavenStationSpawner::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Spawner->SpawnStations();
		bSpawned = true;
	}
}

void UHavenWorldSubsystem::EnsureLocalPlayerBits()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}
		UHavenPlayerComponent::FindOrAdd(PC);
		if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			UHavenWalletComponent::FindOrAdd(PS);
			UHavenChipBagComponent::FindOrAdd(PS);
			UHavenQuestStateComponent::FindOrAdd(PS);
		}
	}
}

void UHavenWorldSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !IsHavenWorld(World))
	{
		return;
	}
	if (!bSpawned)
	{
		EnsureSpawner();
	}
	for (TActorIterator<AHavenCasinoActor> It(World); It; ++It)
	{
		if (AHavenCasinoActor* Legacy = *It)
		{
			Legacy->SetActorHiddenInGame(true);
			Legacy->SetActorEnableCollision(false);
		}
	}
	EnsureLocalPlayerBits();
}

TStatId UHavenWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHavenWorldSubsystem, STATGROUP_Tickables);
}
