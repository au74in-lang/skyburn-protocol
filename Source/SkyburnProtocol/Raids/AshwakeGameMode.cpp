// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/AshwakeGameMode.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/ExtractionPoint.h"
#include "Raids/SupplyDropActor.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Loot/Inventory/LootContainer.h"
#include "Raids/VaultTerminal.h"
#include "Raids/SearchlightPatrol.h"
#include "World/WorldSiteMarker.h"
#include "World/SearchlightRoute.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Core/SkyburnProtocolTypes.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

AAshwakeGameMode::AAshwakeGameMode()
{
	Planet = ESkyburnProtocolPlanet::Ashwake;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AAshwakeGameMode::ConfigurePlanetRules()
{
	Planet = ESkyburnProtocolPlanet::Ashwake;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AAshwakeGameMode::StartPlay()
{
	Super::StartPlay();

	if (URaidInstanceSubsystem* Raid = GetWorld()->GetSubsystem<URaidInstanceSubsystem>())
	{
		Raid->BeginNewInstance();
	}

	SpawnRaidPopulation();
	ScheduleSupplyDrop();

	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Ashwake raid")));
	}
}

void AAshwakeGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	ApplyEqualStart(NewPlayer);
}

void AAshwakeGameMode::ApplyEqualStart(APlayerController* Player)
{
	if (!Player || !HasAuthority())
	{
		return;
	}

	if (URaidInstanceSubsystem* Raid = GetWorld()->GetSubsystem<URaidInstanceSubsystem>())
	{
		if (Raid->IsPlayerLockedOut(Player))
		{
			return;
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UPersistenceSubsystem* Persist = GI->GetSubsystem<UPersistenceSubsystem>())
		{
			Persist->ApplyLoadedState(Player, true);
		}
	}

	if (ASkyburnProtocolPlayerState* PS = Player->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->SetOwnedShip(ESkyburnProtocolShipId::LoanSkiff);
		if (UInventoryComponent* Inv = PS->GetInventory())
		{
			Inv->ClearAll();
		}
		if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
		{
			Attr->ResetToSpawnDefaults();
		}
	}

	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(this, ASkyburnProtocolShipPawn::StaticClass(), Ships);
	for (AActor* Actor : Ships)
	{
		if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(Actor))
		{
			Ship->ApplyShipId(ESkyburnProtocolShipId::LoanSkiff);
			Ship->SetOwnerController(Player);
		}
	}
}

void AAshwakeGameMode::SpawnRaidPopulation()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>();
	FRandomStream Stream(Raid ? Raid->GetLootSeed() : FMath::Rand());

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const int32 RaiderCount = 6 + Stream.RandRange(0, 2);
	for (int32 i = 0; i < RaiderCount; ++i)
	{
		const FVector Loc(800.f + i * 250.f + Stream.FRandRange(-80.f, 80.f), (i % 2 == 0) ? 400.f : -400.f, 120.f);
		World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params);
	}

	struct FStarterCache
	{
		const TCHAR* ItemId;
		ESkyburnProtocolRaidRarity Rarity;
		FVector Location;
	};
	const FStarterCache Starters[] = {
		{ TEXT("gun-1"), ESkyburnProtocolRaidRarity::Common, FVector(-500.f, 5000.f, 50.f) },
		{ TEXT("armor-1"), ESkyburnProtocolRaidRarity::Common, FVector(500.f, 4800.f, 50.f) },
		{ TEXT("ammo"), ESkyburnProtocolRaidRarity::Common, FVector(0.f, 4400.f, 50.f) },
		{ TEXT("medkit"), ESkyburnProtocolRaidRarity::Common, FVector(-900.f, 4600.f, 50.f) },
		{ TEXT("gun-1"), ESkyburnProtocolRaidRarity::Common, FVector(-2800.f, -1000.f, 50.f) },
		{ TEXT("armor-1"), ESkyburnProtocolRaidRarity::Common, FVector(3600.f, 2000.f, 50.f) },
	};
	for (const FStarterCache& Starter : Starters)
	{
		const FVector Jitter(Stream.FRandRange(-350.f, 350.f), Stream.FRandRange(-350.f, 350.f), 0.f);
		if (ALootContainer* Crate = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), Starter.Location + Jitter, FRotator::ZeroRotator, Params))
		{
			TArray<FSkyburnProtocolItemStack> Contents;
			FSkyburnProtocolItemStack Stack;
			Stack.ItemId = Starter.ItemId;
			Stack.Quantity = 1;
			Stack.RaidRarity = Starter.Rarity;
			Contents.Add(Stack);
			Crate->SetContents(Contents);
		}
	}

	const int32 CrateCount = 5 + Stream.RandRange(0, 3);
	for (int32 i = 0; i < CrateCount; ++i)
	{
		const FVector Loc(300.f + i * 180.f + Stream.FRandRange(-120.f, 120.f), 200.f + Stream.FRandRange(-400.f, 400.f), 50.f);
		if (ALootContainer* Crate = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			if (Raid)
			{
				Crate->SetContents(Raid->RollCrateContents(i == CrateCount - 1, 2));
			}
		}
	}

	TArray<AWorldSiteMarker*> VaultSites;
	AWorldSiteMarker::FindByKind(this, ESkyburnProtocolWorldSiteKind::VaultSite, VaultSites);
	if (VaultSites.Num() == 0)
	{
		const FName VaultIds[] = { TEXT("Ashwake_Vault_Town"), TEXT("Ashwake_Vault_Docks"), TEXT("Ashwake_Vault_Ridge") };
		for (const FName& VaultId : VaultIds)
		{
			if (AWorldSiteMarker* Marker = AWorldSiteMarker::FindById(this, VaultId))
			{
				VaultSites.Add(Marker);
			}
		}
	}
	if (VaultSites.Num() > 0)
	{
		for (AWorldSiteMarker* Site : VaultSites)
		{
			if (!Site)
			{
				continue;
			}
			const FVector Loc = Site->GetActorLocation() + FVector(0.f, 0.f, 20.f);
			World->SpawnActor<AVaultTerminal>(AVaultTerminal::StaticClass(), Loc, FRotator::ZeroRotator, Params);
		}
	}
	else
	{
		World->SpawnActor<AVaultTerminal>(AVaultTerminal::StaticClass(), FVector(1400.f, Stream.FRandRange(-200.f, 200.f), 60.f), FRotator::ZeroRotator, Params);
	}

	TArray<ASearchlightRoute*> Routes;
	ASearchlightRoute::FindAll(this, Routes);
	if (Routes.Num() > 0)
	{
		for (ASearchlightRoute* Route : Routes)
		{
			if (!Route)
			{
				continue;
			}
			if (ASearchlightPatrol* Light = World->SpawnActor<ASearchlightPatrol>(ASearchlightPatrol::StaticClass(), Route->GetLocationAlongRoute(0.f), FRotator::ZeroRotator, Params))
			{
				Light->BindRoute(Route);
			}
		}
	}
	else
	{
		World->SpawnActor<ASearchlightPatrol>(ASearchlightPatrol::StaticClass(), FVector(600.f, 0.f, 400.f), FRotator::ZeroRotator, Params);
	}

	const FVector ExtractWest = AWorldSiteMarker::LocationOr(this, TEXT("Ashwake_ExtractPad_West"), FVector(-2800.f, -8000.f, 90.f), 20.f);
	const FVector ExtractEast = AWorldSiteMarker::LocationOr(this, TEXT("Ashwake_ExtractPad_East"), FVector(2800.f, -8000.f, 90.f), 20.f);
	World->SpawnActor<AExtractionPoint>(AExtractionPoint::StaticClass(), ExtractWest, FRotator::ZeroRotator, Params);
	World->SpawnActor<AExtractionPoint>(AExtractionPoint::StaticClass(), ExtractEast, FRotator::ZeroRotator, Params);
}

void AAshwakeGameMode::ScheduleSupplyDrop()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SupplyDropTimer, this, &AAshwakeGameMode::SpawnSupplyDrop, 50.f, false);
	}
}

void AAshwakeGameMode::SpawnSupplyDrop()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	if (URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>())
	{
		if (Raid->IsInstanceClosed())
		{
			return;
		}
	}

	++SupplyDropCount;
	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Supply drop inbound")));
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Land(FMath::FRandRange(-800.f, 1800.f), FMath::FRandRange(-1400.f, 1400.f), 50.f);
	if (ASupplyDropActor* Drop = World->SpawnActor<ASupplyDropActor>(ASupplyDropActor::StaticClass(), Land + FVector(0.f, 0.f, 2200.f), FRotator::ZeroRotator, Params))
	{
		Drop->BeginDrop(Land, SupplyDropCount % 2 == 0);
	}

	World->GetTimerManager().SetTimer(SupplyDropTimer, this, &AAshwakeGameMode::SpawnSupplyDrop, 90.f, false);
}

void AAshwakeGameMode::NotifyPlayerExtracted(APlayerController* Player)
{
	if (!Player || !HasAuthority())
	{
		return;
	}

	if (URaidInstanceSubsystem* Raid = GetWorld()->GetSubsystem<URaidInstanceSubsystem>())
	{
		if (Raid->IsPlayerLockedOut(Player) || Raid->HasExtracted(Player))
		{
			return;
		}
		// Vehicles report atmosphere altitude every tick. Mark ready; atmosphere-exit completes extract.
		Raid->MarkExtractReady(Player);
	}
}
