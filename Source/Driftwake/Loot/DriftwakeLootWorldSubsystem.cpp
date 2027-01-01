// Copyright Driftwake. All Rights Reserved.

#include "Loot/DriftwakeLootWorldSubsystem.h"
#include "Loot/DriftwakeEconomyCatalog.h"
#include "Loot/DriftwakeLootLibrary.h"
#include "Loot/DriftwakePlayerEconomyComponent.h"
#include "Loot/HomesteadEconomyActors.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/DeathLootBag.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "World/WorldSiteMarker.h"
#include "World/OrbitalStationAnchor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Stats/Stats.h"

void UDriftwakeLootWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	EnsureCatalog();
}

TStatId UDriftwakeLootWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDriftwakeLootWorldSubsystem, STATGROUP_Tickables);
}

bool UDriftwakeLootWorldSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDriftwakeLootWorldSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	EnsureCatalog();
	EnsurePlayerEconomy();
	SpawnPlanetServices();
	BindShipCargo();
	TagDeathBags();
	EnsureOrbitalStations();

	ScanTimer += DeltaTime;
	if (ScanTimer >= 0.25f)
	{
		ScanTimer = 0.f;
		CollectRaiderDrops();
	}
}

void UDriftwakeLootWorldSubsystem::EnsureCatalog()
{
	UDriftwakeEconomyCatalog::Get(this);
}

void UDriftwakeLootWorldSubsystem::EnsurePlayerEconomy()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			if (ADriftwakePlayerState* PS = PC->GetPlayerState<ADriftwakePlayerState>())
			{
				UDriftwakePlayerEconomyComponent::FindOrAdd(PS);
				if (UInventoryComponent* Inv = PS->GetInventory())
				{
					Inv->SetInventoryKind(EDriftwakeInventoryKind::Backpack);
				}
			}
		}
	}
}

void UDriftwakeLootWorldSubsystem::SpawnPlanetServices()
{
	if (bSpawnedServices)
	{
		return;
	}

	UWorld* World = GetWorld();
	ADriftwakeGameState* GS = World ? World->GetGameState<ADriftwakeGameState>() : nullptr;
	if (!World || !GS)
	{
		return;
	}

	bSpawnedServices = true;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const EDriftwakePlanet Planet = GS->GetCurrentPlanet();
	if (Planet == EDriftwakePlanet::Haven)
	{
		const FName CosmeticIds[] = {
			TEXT("helmet-dusk"), TEXT("suit-a"), TEXT("suit-b"), TEXT("suit-c"), TEXT("suit-d"),
			TEXT("scarf"), TEXT("visor"), TEXT("skin-ember"), TEXT("skin-bloom"), TEXT("skin-moss"),
			TEXT("skin-frost"), TEXT("skin-nightwake")
		};
		const FVector Shop = AWorldSiteMarker::LocationOr(this, TEXT("Haven_CosmeticsShop"), FVector(2200.f, 400.f, 180.f), -140.f);
		for (int32 i = 0; i < UE_ARRAY_COUNT(CosmeticIds); ++i)
		{
			const FVector Loc = Shop + FVector(-240.f + i * 44.f, 80.f, 0.f);
			if (AHavenCosmeticVendorActor* Vendor = World->SpawnActor<AHavenCosmeticVendorActor>(AHavenCosmeticVendorActor::StaticClass(), Loc, FRotator::ZeroRotator, Params))
			{
				Vendor->CosmeticId = CosmeticIds[i];
			}
		}
	}
	else if (Planet == EDriftwakePlanet::Homestead)
	{
		const FVector HomePad = AWorldSiteMarker::LocationOr(this, TEXT("PlotPad_plot-local-1"), FVector(0.f, 0.f, 20.f), 20.f);
		World->SpawnActor<AHomesteadStashActor>(AHomesteadStashActor::StaticClass(), HomePad + FVector(200.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadVendorActor>(AHomesteadVendorActor::StaticClass(), HomePad + FVector(350.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadHomeUpgradeActor>(AHomesteadHomeUpgradeActor::StaticClass(), HomePad + FVector(500.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadResearchActor>(AHomesteadResearchActor::StaticClass(), HomePad + FVector(650.f, -200.f, 20.f), FRotator::ZeroRotator, Params);

		const EDriftwakeShipId Ships[] = { EDriftwakeShipId::Needlewake, EDriftwakeShipId::Keelrunner, EDriftwakeShipId::Holdfast };
		for (int32 i = 0; i < 3; ++i)
		{
			if (AHomesteadShipShopActor* Shop = World->SpawnActor<AHomesteadShipShopActor>(AHomesteadShipShopActor::StaticClass(), HomePad + FVector(200.f + i * 160.f, -360.f, 20.f), FRotator::ZeroRotator, Params))
			{
				Shop->ShipForSale = Ships[i];
			}
		}

		const EDriftwakeBusinessKind Kinds[] = { EDriftwakeBusinessKind::Shipping, EDriftwakeBusinessKind::Refinery, EDriftwakeBusinessKind::YardShop };
		for (int32 i = 0; i < 3; ++i)
		{
			if (AHomesteadBusinessActor* Business = World->SpawnActor<AHomesteadBusinessActor>(AHomesteadBusinessActor::StaticClass(), HomePad + FVector(200.f + i * 180.f, -520.f, 20.f), FRotator::ZeroRotator, Params))
			{
				Business->Kind = Kinds[i];
			}
		}
	}
	else if (Planet == EDriftwakePlanet::Ashwake)
	{
		SpawnAshwakeContainers();
	}
}

void UDriftwakeLootWorldSubsystem::SpawnAshwakeContainers()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	auto SpawnTyped = [World](EDriftwakeLootContainerType Type, const FVector& Loc)
	{
		if (ALootContainer* Container = UDriftwakeLootLibrary::SpawnContainer(World, Type, Loc, FRotator::ZeroRotator))
		{
			Container->SetContainerType(Type);
		}
	};

	SpawnTyped(EDriftwakeLootContainerType::Locker, FVector(1100.f, 250.f, 50.f));
	SpawnTyped(EDriftwakeLootContainerType::Locker, FVector(1250.f, -250.f, 50.f));
	SpawnTyped(EDriftwakeLootContainerType::DisplayCase, FVector(1500.f, 180.f, 50.f));
	SpawnTyped(EDriftwakeLootContainerType::DisplayCase, FVector(1500.f, -180.f, 50.f));
	SpawnTyped(EDriftwakeLootContainerType::Crate, FVector(-400.f, 800.f, 50.f));
	const FVector VaultTown = AWorldSiteMarker::LocationOr(this, TEXT("Ashwake_Vault_Town"), FVector(1400.f, 0.f, 70.f), -20.f);
	SpawnTyped(EDriftwakeLootContainerType::Vault, VaultTown + FVector(80.f, 0.f, 0.f));
}

void UDriftwakeLootWorldSubsystem::BindShipCargo()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(World, ADriftwakeShipPawn::StaticClass(), Ships);
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);

	for (AActor* Actor : Ships)
	{
		ADriftwakeShipPawn* Ship = Cast<ADriftwakeShipPawn>(Actor);
		if (!Ship || BoundShips.Contains(TWeakObjectPtr<ADriftwakeShipPawn>(Ship)))
		{
			continue;
		}

		if (UInventoryComponent* Cargo = Ship->GetCargo())
		{
			Cargo->SetInventoryKind(EDriftwakeInventoryKind::ShipCargo);
			int32 Slots = DriftwakeConstants::ShipHoldCapacity;
			if (Catalog)
			{
				if (const FDriftwakeShipRow* Row = Catalog->FindShipPrice(Ship->GetShipId()))
				{
					Slots = FMath::Max(1, Row->CargoSlots);
				}
			}
			Cargo->SetCapacity(Slots);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AShipCargoAccessActor* Access = World->SpawnActor<AShipCargoAccessActor>(AShipCargoAccessActor::StaticClass(), Ship->GetActorLocation() + FVector(0.f, 120.f, 0.f), FRotator::ZeroRotator, Params))
			{
				Access->AttachToActor(Ship, FAttachmentTransformRules::KeepWorldTransform);
				Access->BindToCargo(Cargo);
			}
		}
		BoundShips.Add(Ship);
	}
}

void UDriftwakeLootWorldSubsystem::CollectRaiderDrops()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Raiders;
	UGameplayStatics::GetAllActorsOfClass(World, ARaiderCharacter::StaticClass(), Raiders);
	for (AActor* Actor : Raiders)
	{
		ARaiderCharacter* Raider = Cast<ARaiderCharacter>(Actor);
		if (!Raider || !Raider->IsEliminated() || DroppedRaiders.Contains(TWeakObjectPtr<ARaiderCharacter>(Raider)))
		{
			continue;
		}

		if (ALootContainer* Drop = UDriftwakeLootLibrary::SpawnContainer(World, EDriftwakeLootContainerType::RaiderDrop, Raider->GetActorLocation(), FRotator::ZeroRotator))
		{
			Drop->SetContainerType(EDriftwakeLootContainerType::RaiderDrop);
		}
		DroppedRaiders.Add(Raider);
	}
}

void UDriftwakeLootWorldSubsystem::EnsureOrbitalStations()
{
	UWorld* World = GetWorld();
	ADriftwakeGameState* GS = World ? World->GetGameState<ADriftwakeGameState>() : nullptr;
	if (!World || !GS || GS->GetCurrentPlanet() != EDriftwakePlanet::Homestead)
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(World, AHomesteadOrbitalStationActor::StaticClass(), Existing);

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ADriftwakePlayerState* PS = PC ? PC->GetPlayerState<ADriftwakePlayerState>() : nullptr;
		if (!PS || !PS->IsHomeowner())
		{
			continue;
		}

		const EDriftwakeHomeTier Tier = PS->GetHomeTier();
		if (Tier != EDriftwakeHomeTier::T3 && Tier != EDriftwakeHomeTier::T4)
		{
			continue;
		}

		AOrbitalStationAnchor* Anchor = AOrbitalStationAnchor::FindForPlot(this, PS->GetHomePlotId());
		if (!Anchor)
		{
			continue;
		}
		if (Tier == EDriftwakeHomeTier::T3 && Anchor->MinHomeTier == EDriftwakeHomeTier::T4)
		{
			continue;
		}

		AHomesteadOrbitalStationActor* Station = nullptr;
		for (AActor* Actor : Existing)
		{
			if (AHomesteadOrbitalStationActor* Candidate = Cast<AHomesteadOrbitalStationActor>(Actor))
			{
				if (Candidate->PlotId == PS->GetHomePlotId())
				{
					Station = Candidate;
					break;
				}
			}
		}

		if (!Station)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Station = World->SpawnActor<AHomesteadOrbitalStationActor>(AHomesteadOrbitalStationActor::StaticClass(), Anchor->GetActorLocation(), FRotator::ZeroRotator, Params);
			if (Station)
			{
				Station->PlotId = PS->GetHomePlotId();
				Existing.Add(Station);
			}
		}
		if (Station)
		{
			Station->AttachToAnchor(Anchor, Tier);
		}
	}
}

void UDriftwakeLootWorldSubsystem::TagDeathBags()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	TArray<AActor*> Bags;
	UGameplayStatics::GetAllActorsOfClass(World, ADeathLootBag::StaticClass(), Bags);
	for (AActor* Actor : Bags)
	{
		if (ALootContainer* Bag = Cast<ALootContainer>(Actor))
		{
			if (Bag->GetContainerType() != EDriftwakeLootContainerType::DeathBag)
			{
				Bag->SetContainerType(EDriftwakeLootContainerType::DeathBag);
			}
		}
	}
}
