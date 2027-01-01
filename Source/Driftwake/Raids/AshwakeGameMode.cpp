// Copyright Driftwake. All Rights Reserved.

#include "Raids/AshwakeGameMode.h"
#include "Framework/DriftwakeGameState.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Loot/Inventory/LootContainer.h"
#include "Raids/VaultTerminal.h"
#include "Raids/SearchlightPatrol.h"
#include "Engine/World.h"
#include "Core/DriftwakeTypes.h"

AAshwakeGameMode::AAshwakeGameMode()
{
	Planet = EDriftwakePlanet::Ashwake;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AAshwakeGameMode::ConfigurePlanetRules()
{
	Planet = EDriftwakePlanet::Ashwake;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AAshwakeGameMode::StartPlay()
{
	Super::StartPlay();
	SpawnRaidPopulation();

	if (ADriftwakeGameState* GS = GetGameState<ADriftwakeGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("ASHWAKE RAID")));
	}
}

void AAshwakeGameMode::SpawnRaidPopulation()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	for (int32 i = 0; i < 6; ++i)
	{
		const FVector Loc(800.f + i * 250.f, (i % 2 == 0) ? 400.f : -400.f, 120.f);
		World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params);
	}

	struct FStarterCache
	{
		const TCHAR* ItemId;
		EDriftwakeRaidRarity Rarity;
		FVector Location;
	};
	const FStarterCache Starters[] = {
		{ TEXT("gun-1"), EDriftwakeRaidRarity::Common, FVector(-500.f, 5000.f, 50.f) },
		{ TEXT("armor-1"), EDriftwakeRaidRarity::Common, FVector(500.f, 4800.f, 50.f) },
		{ TEXT("ammo"), EDriftwakeRaidRarity::Common, FVector(0.f, 4400.f, 50.f) },
		{ TEXT("medkit"), EDriftwakeRaidRarity::Common, FVector(-900.f, 4600.f, 50.f) },
		{ TEXT("gun-1"), EDriftwakeRaidRarity::Common, FVector(-2800.f, -1000.f, 50.f) },
		{ TEXT("armor-1"), EDriftwakeRaidRarity::Common, FVector(3600.f, 2000.f, 50.f) },
	};
	for (const FStarterCache& Starter : Starters)
	{
		if (ALootContainer* Crate = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), Starter.Location, FRotator::ZeroRotator, Params))
		{
			TArray<FDriftwakeItemStack> Contents;
			FDriftwakeItemStack Stack;
			Stack.ItemId = Starter.ItemId;
			Stack.Quantity = 1;
			Stack.RaidRarity = Starter.Rarity;
			Contents.Add(Stack);
			Crate->SetContents(Contents);
		}
	}

	for (int32 i = 0; i < 5; ++i)
	{
		const FVector Loc(300.f + i * 180.f, 200.f, 50.f);
		if (ALootContainer* Crate = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			TArray<FDriftwakeItemStack> Contents;
			FDriftwakeItemStack Stack;
			Stack.ItemId = (i % 2 == 0) ? TEXT("scrap") : TEXT("plating");
			Stack.Quantity = 2;
			Stack.RaidRarity = (i == 4) ? EDriftwakeRaidRarity::Rare : EDriftwakeRaidRarity::Common;
			if (i == 4)
			{
				Stack.ItemId = TEXT("azure");
			}
			Contents.Add(Stack);
			Crate->SetContents(Contents);
		}
	}

	World->SpawnActor<AVaultTerminal>(AVaultTerminal::StaticClass(), FVector(1400.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
	World->SpawnActor<ASearchlightPatrol>(ASearchlightPatrol::StaticClass(), FVector(600.f, 0.f, 400.f), FRotator::ZeroRotator, Params);
}

void AAshwakeGameMode::NotifyPlayerExtracted(APlayerController* Player)
{
	if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
	{
		Respawn->NotifyExtracted(Player);
	}

	if (ADriftwakeGameState* GS = GetGameState<ADriftwakeGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("EXTRACTED")));
	}
}
