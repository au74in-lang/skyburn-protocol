// Copyright Driftwake. All Rights Reserved.

#include "Loot/HomesteadEconomyActors.h"
#include "Loot/DriftwakeEconomyCatalog.h"
#include "Loot/DriftwakeLootLibrary.h"
#include "Loot/DriftwakePlayerEconomyComponent.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakeGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "World/OrbitalStationAnchor.h"

namespace
{
	void SetupGreyboxMesh(UStaticMeshComponent* Mesh, const FVector& Scale)
	{
		if (!Mesh)
		{
			return;
		}
		if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			Mesh->SetStaticMesh(CubeMesh);
			Mesh->SetWorldScale3D(Scale);
		}
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	}

	UDriftwakePlayerEconomyComponent* EconomyOf(APawn* Pawn)
	{
		ADriftwakePlayerState* PS = UDriftwakeLootLibrary::GetDriftwakePlayerState(Pawn);
		return UDriftwakePlayerEconomyComponent::FindOrAdd(PS);
	}
}

AHomesteadStashActor::AHomesteadStashActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.9f, 0.6f, 0.7f));
}

void AHomesteadStashActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn);
	UInventoryComponent* Stash = Economy ? Economy->GetHomesteadStash() : nullptr;
	UInventoryComponent* Pack = UDriftwakeLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Stash || !Pack)
	{
		return;
	}

	// Deposit carried raid loot into the homestead stash. Leftovers stay in the backpack.
	const TArray<FDriftwakeItemStack> Carried = Pack->DumpAllItems();
	for (const FDriftwakeItemStack& Stack : Carried)
	{
		if (Stash->AddItem(Stack))
		{
			Pack->RemoveItem(Stack.ItemId, Stack.Quantity);
		}
	}
}

FText AHomesteadStashActor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Deposit to homestead stash"));
}

bool AHomesteadStashActor::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn != nullptr;
}

AHomesteadVendorActor::AHomesteadVendorActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.8f, 0.8f, 1.0f));
}

void AHomesteadVendorActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() != EDriftwakePlanet::Homestead)
	{
		return;
	}

	UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn);
	UInventoryComponent* Pack = UDriftwakeLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Economy || !Pack)
	{
		return;
	}

	const TArray<FDriftwakeItemStack> Carried = Pack->DumpAllItems();
	for (const FDriftwakeItemStack& Stack : Carried)
	{
		Economy->TrySellItem(Stack.ItemId, Stack.Quantity);
	}
}

FText AHomesteadVendorActor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Sell loot"));
}

AHomesteadShipShopActor::AHomesteadShipShopActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(1.2f, 0.6f, 0.8f));
}

void AHomesteadShipShopActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyShip(ShipForSale);
	}
}

FText AHomesteadShipShopActor::GetInteractPrompt() const
{
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeShipRow* Row = Catalog ? Catalog->FindShipPrice(ShipForSale) : nullptr;
	const int32 Price = Row ? Row->Price : 0;
	const FString Name = Row ? Row->DisplayName.ToString() : TEXT("Ship");
	return FText::FromString(FString::Printf(TEXT("Buy %s for %d scrip"), *Name, Price));
}

AHomesteadHomeUpgradeActor::AHomesteadHomeUpgradeActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(1.0f, 1.0f, 1.2f));
}

void AHomesteadHomeUpgradeActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryUpgradeHome();
	}
}

FText AHomesteadHomeUpgradeActor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Upgrade home"));
}

AHomesteadResearchActor::AHomesteadResearchActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.6f, 0.6f, 1.1f));
}

void AHomesteadResearchActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyResearch(Node);
	}
}

FText AHomesteadResearchActor::GetInteractPrompt() const
{
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const int32 NextRank = 1;
	const FDriftwakeResearchCostRow* Cost = Catalog ? Catalog->FindResearchCost(Node, NextRank) : nullptr;
	const int32 Price = Cost ? Cost->ScripCost : 0;
	return FText::FromString(FString::Printf(TEXT("Research next rank (%d scrip)"), Price));
}

AHomesteadBusinessActor::AHomesteadBusinessActor()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(1.4f, 1.0f, 1.0f));
}

void AHomesteadBusinessActor::BeginPlay()
{
	Super::BeginPlay();
}

void AHomesteadBusinessActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHomesteadBusinessActor, bBuilt);
	DOREPLIFETIME(AHomesteadBusinessActor, Rank);
	DOREPLIFETIME(AHomesteadBusinessActor, PendingIncome);
	DOREPLIFETIME(AHomesteadBusinessActor, OwnerName);
}

void AHomesteadBusinessActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Accrue(DeltaSeconds);
	}
}

void AHomesteadBusinessActor::Accrue(float DeltaSeconds)
{
	if (!bBuilt || Rank <= 0)
	{
		return;
	}
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
	if (!Row)
	{
		return;
	}
	UnbankedFraction += Row->IncomeForRank(Rank) * DeltaSeconds;
	if (UnbankedFraction >= 1.f)
	{
		const float Whole = FMath::FloorToFloat(UnbankedFraction);
		PendingIncome = FMath::Min(Row->PendingCap, PendingIncome + Whole);
		UnbankedFraction -= Whole;
	}
	else
	{
		PendingIncome = FMath::Min(Row->PendingCap, PendingIncome);
	}
}

void AHomesteadBusinessActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}

	ADriftwakePlayerState* PS = UDriftwakeLootLibrary::GetDriftwakePlayerState(InstigatorPawn);
	if (!PS)
	{
		return;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
	if (!Row)
	{
		return;
	}

	if (!bBuilt)
	{
		if (!PS->IsHomeowner() || !PS->SpendCurrency(Row->BuildCost))
		{
			return;
		}
		bBuilt = true;
		Rank = 1;
		OwnerName = PS->GetPlayerName();
		SetOwner(InstigatorPawn->GetController());
		return;
	}

	const bool bOwner = OwnerName == PS->GetPlayerName();
	if (bOwner)
	{
		const int32 Payout = FMath::FloorToInt(PendingIncome);
		if (Payout > 0)
		{
			PS->AddCurrency(Payout);
			PendingIncome -= static_cast<float>(Payout);
		}
		return;
	}

	// Homestead businesses are raidable. A visitor can steal pending scrip.
	const int32 Stolen = FMath::FloorToInt(PendingIncome);
	if (Stolen > 0)
	{
		PS->AddCurrency(Stolen);
		PendingIncome = 0.f;
	}
}

FText AHomesteadBusinessActor::GetInteractPrompt() const
{
	if (!bBuilt)
	{
		UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
		const FDriftwakeBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
		const int32 Cost = Row ? Row->BuildCost : 0;
		return FText::FromString(FString::Printf(TEXT("Build business for %d scrip"), Cost));
	}
	return FText::FromString(TEXT("Collect or raid business income"));
}

float AHomesteadBusinessActor::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (HasAuthority() && bBuilt && PendingIncome > 0.f)
	{
		PendingIncome = FMath::Max(0.f, PendingIncome - DamageAmount * 0.25f);
	}
	return Applied;
}

AHavenCosmeticVendorActor::AHavenCosmeticVendorActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.5f, 0.5f, 1.2f));
}

void AHavenCosmeticVendorActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() != EDriftwakePlanet::Haven)
	{
		return;
	}
	if (UDriftwakePlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyCosmetic(CosmeticId);
	}
}

FText AHavenCosmeticVendorActor::GetInteractPrompt() const
{
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeCosmeticRow* Row = Catalog ? Catalog->FindCosmetic(CosmeticId) : nullptr;
	if (!Row)
	{
		return FText::FromString(TEXT("Buy cosmetic"));
	}
	return FText::FromString(FString::Printf(TEXT("Buy %s for %d scrip"), *Row->DisplayName.ToString(), Row->Price));
}

AShipCargoAccessActor::AShipCargoAccessActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.5f, 0.4f, 0.4f));
}

void AShipCargoAccessActor::BindToCargo(UInventoryComponent* InCargo)
{
	Cargo = InCargo;
}

void AShipCargoAccessActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !Cargo || !UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn, 420.f))
	{
		return;
	}
	UInventoryComponent* Pack = UDriftwakeLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Pack)
	{
		return;
	}

	// First press stows backpack into cargo. If the backpack is empty, withdraw cargo.
	if (Pack->DumpAllItems().Num() > 0)
	{
		const TArray<FDriftwakeItemStack> Carried = Pack->DumpAllItems();
		for (const FDriftwakeItemStack& Stack : Carried)
		{
			if (Cargo->AddItem(Stack))
			{
				Pack->RemoveItem(Stack.ItemId, Stack.Quantity);
			}
		}
	}
	else
	{
		const TArray<FDriftwakeItemStack> Stored = Cargo->DumpAllItems();
		for (const FDriftwakeItemStack& Stack : Stored)
		{
			if (Pack->AddItem(Stack))
			{
				Cargo->RemoveItem(Stack.ItemId, Stack.Quantity);
			}
		}
	}
}

AHomesteadOrbitalStationActor::AHomesteadOrbitalStationActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(8.f, 8.f, 3.f));
}

void AHomesteadOrbitalStationActor::AttachToAnchor(AActor* Anchor, EDriftwakeHomeTier Tier)
{
	StationTier = Tier;
	if (!Anchor)
	{
		return;
	}
	SetActorLocation(Anchor->GetActorLocation());
	AttachToActor(Anchor, FAttachmentTransformRules::KeepWorldTransform);
	if (Mesh)
	{
		const float Scale = (Tier == EDriftwakeHomeTier::T4) ? 12.f : 8.f;
		Mesh->SetWorldScale3D(FVector(Scale, Scale, Scale * 0.35f));
	}
}

FText AShipCargoAccessActor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Open ship cargo"));
}

bool AShipCargoAccessActor::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn != nullptr && Cargo != nullptr;
}
