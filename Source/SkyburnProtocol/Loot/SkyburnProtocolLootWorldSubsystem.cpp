// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/SkyburnProtocolLootWorldSubsystem.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "Loot/HomesteadEconomyActors.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Ships/SkyburnProtocolShipCargoComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/DeathLootBag.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "World/WorldSiteMarker.h"
#include "World/OrbitalStationAnchor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Stats/Stats.h"

void USkyburnProtocolLootWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	EnsureCatalog();
}

TStatId USkyburnProtocolLootWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USkyburnProtocolLootWorldSubsystem, STATGROUP_Tickables);
}

bool USkyburnProtocolLootWorldSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USkyburnProtocolLootWorldSubsystem::Tick(float DeltaTime)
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

void USkyburnProtocolLootWorldSubsystem::EnsureCatalog()
{
	USkyburnProtocolEconomyCatalog::Get(this);
}

void USkyburnProtocolLootWorldSubsystem::EnsurePlayerEconomy()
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
			if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
			{
				USkyburnProtocolPlayerEconomyComponent::FindOrAdd(PS);
				if (UInventoryComponent* Inv = PS->GetInventory())
				{
					Inv->SetInventoryKind(ESkyburnProtocolInventoryKind::Backpack);
				}
			}
		}
	}
}

void USkyburnProtocolLootWorldSubsystem::SpawnPlanetServices()
{
	if (bSpawnedServices)
	{
		return;
	}

	UWorld* World = GetWorld();
	ASkyburnProtocolGameState* GS = World ? World->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (!World || !GS)
	{
		return;
	}

	bSpawnedServices = true;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const ESkyburnProtocolPlanet Planet = GS->GetCurrentPlanet();
	if (Planet == ESkyburnProtocolPlanet::Haven)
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
	else if (Planet == ESkyburnProtocolPlanet::Homestead)
	{
		const FVector HomePad = AWorldSiteMarker::LocationOr(this, TEXT("PlotPad_plot-local-1"), FVector(0.f, 0.f, 20.f), 20.f);
		World->SpawnActor<AHomesteadStashActor>(AHomesteadStashActor::StaticClass(), HomePad + FVector(200.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadVendorActor>(AHomesteadVendorActor::StaticClass(), HomePad + FVector(350.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadHomeUpgradeActor>(AHomesteadHomeUpgradeActor::StaticClass(), HomePad + FVector(500.f, -200.f, 20.f), FRotator::ZeroRotator, Params);
		World->SpawnActor<AHomesteadResearchActor>(AHomesteadResearchActor::StaticClass(), HomePad + FVector(650.f, -200.f, 20.f), FRotator::ZeroRotator, Params);

		const ESkyburnProtocolShipId Ships[] = { ESkyburnProtocolShipId::Needlewake, ESkyburnProtocolShipId::Keelrunner, ESkyburnProtocolShipId::Holdfast };
		for (int32 i = 0; i < 3; ++i)
		{
			if (AHomesteadShipShopActor* Shop = World->SpawnActor<AHomesteadShipShopActor>(AHomesteadShipShopActor::StaticClass(), HomePad + FVector(200.f + i * 160.f, -360.f, 20.f), FRotator::ZeroRotator, Params))
			{
				Shop->ShipForSale = Ships[i];
			}
		}

		const ESkyburnProtocolBusinessKind Kinds[] = { ESkyburnProtocolBusinessKind::Shipping, ESkyburnProtocolBusinessKind::Refinery, ESkyburnProtocolBusinessKind::YardShop };
		for (int32 i = 0; i < 3; ++i)
		{
			if (AHomesteadBusinessActor* Business = World->SpawnActor<AHomesteadBusinessActor>(AHomesteadBusinessActor::StaticClass(), HomePad + FVector(200.f + i * 180.f, -520.f, 20.f), FRotator::ZeroRotator, Params))
			{
				Business->Kind = Kinds[i];
			}
		}
	}
	else if (Planet == ESkyburnProtocolPlanet::Ashwake)
	{
		SpawnAshwakeContainers();
	}
}

void USkyburnProtocolLootWorldSubsystem::SpawnAshwakeContainers()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	auto SpawnTyped = [World](ESkyburnProtocolLootContainerType Type, const FVector& Loc)
	{
		if (ALootContainer* Container = USkyburnProtocolLootLibrary::SpawnContainer(World, Type, Loc, FRotator::ZeroRotator))
		{
			Container->SetContainerType(Type);
		}
	};

	SpawnTyped(ESkyburnProtocolLootContainerType::Locker, FVector(1100.f, 250.f, 50.f));
	SpawnTyped(ESkyburnProtocolLootContainerType::Locker, FVector(1250.f, -250.f, 50.f));
	SpawnTyped(ESkyburnProtocolLootContainerType::DisplayCase, FVector(1500.f, 180.f, 50.f));
	SpawnTyped(ESkyburnProtocolLootContainerType::DisplayCase, FVector(1500.f, -180.f, 50.f));
	SpawnTyped(ESkyburnProtocolLootContainerType::Crate, FVector(-400.f, 800.f, 50.f));
	const FVector VaultTown = AWorldSiteMarker::LocationOr(this, TEXT("Ashwake_Vault_Town"), FVector(1400.f, 0.f, 70.f), -20.f);
	SpawnTyped(ESkyburnProtocolLootContainerType::Vault, VaultTown + FVector(80.f, 0.f, 0.f));
}

void USkyburnProtocolLootWorldSubsystem::BindShipCargo()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(World, ASkyburnProtocolShipPawn::StaticClass(), Ships);
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);

	for (AActor* Actor : Ships)
	{
		ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(Actor);
		if (!Ship || BoundShips.Contains(TWeakObjectPtr<ASkyburnProtocolShipPawn>(Ship)))
		{
			continue;
		}

		if (UInventoryComponent* Cargo = Ship->GetCargo())
		{
			Cargo->SetInventoryKind(ESkyburnProtocolInventoryKind::ShipCargo);
			ESkyburnProtocolProgressionTier ShipTier = ESkyburnProtocolProgressionTier::Common;
			if (Catalog)
			{
				if (const FSkyburnProtocolShipRow* Row = Catalog->FindShipPrice(Ship->GetShipId()))
				{
					ShipTier = Row->Tier;
				}
			}
			const int32 Slots = USkyburnProtocolInventoryConfig::ShipStorageFor(Ship->GetShipId(), ShipTier);
			Cargo->SetCapacity(Slots);
			if (USkyburnProtocolShipCargoComponent* Hold = Ship->FindComponentByClass<USkyburnProtocolShipCargoComponent>())
			{
				Hold->SetCargoCapacity(USkyburnProtocolInventoryConfig::ShipCargoFor(Ship->GetShipId(), ShipTier));
			}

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

void USkyburnProtocolLootWorldSubsystem::CollectRaiderDrops()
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

		if (ALootContainer* Drop = USkyburnProtocolLootLibrary::SpawnContainer(World, ESkyburnProtocolLootContainerType::RaiderDrop, Raider->GetActorLocation(), FRotator::ZeroRotator))
		{
			Drop->SetContainerType(ESkyburnProtocolLootContainerType::RaiderDrop);
		}
		DroppedRaiders.Add(Raider);
	}
}

void USkyburnProtocolLootWorldSubsystem::EnsureOrbitalStations()
{
	UWorld* World = GetWorld();
	ASkyburnProtocolGameState* GS = World ? World->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (!World || !GS || GS->GetCurrentPlanet() != ESkyburnProtocolPlanet::Homestead)
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(World, AHomesteadOrbitalStationActor::StaticClass(), Existing);

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
		if (!PS || !PS->IsHomeowner())
		{
			continue;
		}

		const ESkyburnProtocolHomeTier Tier = PS->GetHomeTier();
		if (Tier != ESkyburnProtocolHomeTier::T3 && Tier != ESkyburnProtocolHomeTier::T4)
		{
			continue;
		}

		AOrbitalStationAnchor* Anchor = AOrbitalStationAnchor::FindForPlot(this, PS->GetHomePlotId());
		if (!Anchor)
		{
			continue;
		}
		if (Tier == ESkyburnProtocolHomeTier::T3 && Anchor->MinHomeTier == ESkyburnProtocolHomeTier::T4)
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

void USkyburnProtocolLootWorldSubsystem::TagDeathBags()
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
			if (Bag->GetContainerType() != ESkyburnProtocolLootContainerType::DeathBag)
			{
				Bag->SetContainerType(ESkyburnProtocolLootContainerType::DeathBag);
			}
		}
	}
}
