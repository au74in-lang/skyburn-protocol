// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenStationSpawner.h"
#include "Haven/HavenBlackjackTableActor.h"
#include "Haven/HavenCasinoActors.h"
#include "Haven/HavenRouletteTableActor.h"
#include "Haven/HavenStationActor.h"
#include "Haven/HavenStationLayout.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

AHavenStationSpawner::AHavenStationSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}

void AHavenStationSpawner::BeginPlay()
{
	Super::BeginPlay();
	if (bAutoSpawnOnPlay && HasAuthority())
	{
		SpawnStations();
	}
}

FVector AHavenStationSpawner::ResolveOrigin() const
{
	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), Starts);
	if (Starts.Num() > 0 && Starts[0])
	{
		return Starts[0]->GetActorLocation();
	}
	return GetActorLocation();
}

bool AHavenStationSpawner::ShouldSpawn(EHavenStationKind Kind) const
{
	switch (Kind)
	{
	case EHavenStationKind::RouletteTable:
	case EHavenStationKind::CasinoTable:
	case EHavenStationKind::SlotMachine: return bSpawnCasino;
	case EHavenStationKind::CasinoDealer: return bSpawnCasino && bSpawnDealers;
	case EHavenStationKind::CosmeticsKiosk: return bSpawnCosmetics;
	case EHavenStationKind::QuestTerminal: return bSpawnQuestTerminal;
	case EHavenStationKind::QuestGiver: return bSpawnQuestGiver;
	case EHavenStationKind::MarketStall: return bSpawnMarketStalls;
	case EHavenStationKind::Seat: return bSpawnSeats;
	default: return true;
	}
}

void AHavenStationSpawner::ClearStations()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AHavenStationActor> It(World); It; ++It)
	{
		if (AHavenStationActor* Station = *It)
		{
			Station->Destroy();
		}
	}
}

void AHavenStationSpawner::SpawnStations()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// Haven stations belong on Haven only. A default planet of Haven on the game state
	// can make other maps look like Haven during BeginPlay, which drops checkerboard
	// station cubes beside the planet spawn.
	if (!World->GetMapName().Contains(TEXT("Haven")))
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(this, AHavenStationActor::StaticClass(), Existing);
	if (Existing.Num() > 0)
	{
		return;
	}

	const FVector Origin = ResolveOrigin();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const FHavenStationRow& Row : FHavenStationLayout::GetRows())
	{
		if (!Row.bEnabled || !ShouldSpawn(Row.Kind))
		{
			continue;
		}

		const FVector Location = bUseIslandLocations ? Row.IslandLocation : (Origin + Row.StartOffset);
		const FRotator Rotation(0.f, Row.Yaw, 0.f);
		AHavenStationActor* Spawned = nullptr;

		switch (Row.Kind)
		{
		case EHavenStationKind::RouletteTable:
			Spawned = World->SpawnActor<AHavenRouletteTableActor>(AHavenRouletteTableActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::CasinoDealer:
			break;
		case EHavenStationKind::CasinoTable:
			if (Row.CasinoGame == ESkyburnProtocolCasinoGame::Blackjack)
			{
				Spawned = World->SpawnActor<AHavenBlackjackTableActor>(AHavenBlackjackTableActor::StaticClass(), Location, Rotation, Params);
			}
			else if (AHavenCasinoTableActor* Table = World->SpawnActor<AHavenCasinoTableActor>(AHavenCasinoTableActor::StaticClass(), Location, Rotation, Params))
			{
				Table->Game = Row.CasinoGame;
				Spawned = Table;
			}
			break;
		case EHavenStationKind::SlotMachine:
			Spawned = World->SpawnActor<AHavenSlotMachineActor>(AHavenSlotMachineActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::CosmeticsKiosk:
			Spawned = World->SpawnActor<AHavenCosmeticsKioskActor>(AHavenCosmeticsKioskActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::QuestTerminal:
			Spawned = World->SpawnActor<AHavenQuestTerminalActor>(AHavenQuestTerminalActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::QuestGiver:
			Spawned = World->SpawnActor<AHavenQuestGiverActor>(AHavenQuestGiverActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::MarketStall:
			Spawned = World->SpawnActor<AHavenMarketStallActor>(AHavenMarketStallActor::StaticClass(), Location, Rotation, Params);
			break;
		case EHavenStationKind::Seat:
			Spawned = World->SpawnActor<AHavenSeatActor>(AHavenSeatActor::StaticClass(), Location, Rotation, Params);
			break;
		default:
			break;
		}

		if (Spawned)
		{
			Spawned->StationId = Row.StationId;
			Spawned->StationKind = Row.Kind;
			Spawned->DisplayName = FText::FromString(Row.DisplayName);
			Spawned->PromptAction = FText::FromString(Row.PromptAction);
		}
	}
}
