// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/HomesteadEconomyActors.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DamageEvents.h"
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

	USkyburnProtocolPlayerEconomyComponent* EconomyOf(APawn* Pawn)
	{
		ASkyburnProtocolPlayerState* PS = USkyburnProtocolLootLibrary::GetSkyburnProtocolPlayerState(Pawn);
		return USkyburnProtocolPlayerEconomyComponent::FindOrAdd(PS);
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn);
	UInventoryComponent* Stash = Economy ? Economy->GetHomesteadStash() : nullptr;
	UInventoryComponent* Pack = USkyburnProtocolLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Stash || !Pack)
	{
		return;
	}

	// Deposit carried raid loot into the homestead stash. Leftovers stay in the backpack.
	const TArray<FSkyburnProtocolItemStack> Carried = Pack->DumpAllItems();
	for (const FSkyburnProtocolItemStack& Stack : Carried)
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() != ESkyburnProtocolPlanet::Homestead)
	{
		return;
	}

	USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn);
	UInventoryComponent* Pack = USkyburnProtocolLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Economy || !Pack)
	{
		return;
	}

	const TArray<FSkyburnProtocolItemStack> Carried = Pack->DumpAllItems();
	for (const FSkyburnProtocolItemStack& Stack : Carried)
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyShip(ShipForSale);
	}
}

FText AHomesteadShipShopActor::GetInteractPrompt() const
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolShipRow* Row = Catalog ? Catalog->FindShipPrice(ShipForSale) : nullptr;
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyResearch(Node);
	}
}

FText AHomesteadResearchActor::GetInteractPrompt() const
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const int32 NextRank = 1;
	const FSkyburnProtocolResearchCostRow* Cost = Catalog ? Catalog->FindResearchCost(Node, NextRank) : nullptr;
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
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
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
	if (!HasAuthority() || !InstigatorPawn || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}

	ASkyburnProtocolPlayerState* PS = USkyburnProtocolLootLibrary::GetSkyburnProtocolPlayerState(InstigatorPawn);
	if (!PS)
	{
		return;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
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
		USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
		const FSkyburnProtocolBusinessRow* Row = Catalog ? Catalog->FindBusiness(Kind) : nullptr;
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
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() != ESkyburnProtocolPlanet::Haven)
	{
		return;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyCosmetic(CosmeticId);
	}
}

FText AHavenCosmeticVendorActor::GetInteractPrompt() const
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCosmeticRow* Row = Catalog ? Catalog->FindCosmetic(CosmeticId) : nullptr;
	if (!Row)
	{
		return FText::FromString(TEXT("Buy cosmetic"));
	}
	return FText::FromString(FString::Printf(TEXT("Buy %s for %d scrip"), *Row->DisplayName.ToString(), Row->Price));
}

AHavenGearVendorActor::AHavenGearVendorActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	SetupGreyboxMesh(Mesh, FVector(0.7f, 0.7f, 1.1f));
}

void AHavenGearVendorActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Economy = EconomyOf(InstigatorPawn))
	{
		Economy->TryBuyItem(ItemId, 1);
	}
}

FText AHavenGearVendorActor::GetInteractPrompt() const
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const int32 Price = Catalog ? Catalog->GetItemSellPrice(ItemId) : 0;
	return FText::FromString(FString::Printf(TEXT("Buy %s for %d scrip"), *ItemId.ToString(), Price));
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
	if (!HasAuthority() || !Cargo || !USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn, 420.f))
	{
		return;
	}
	UInventoryComponent* Pack = USkyburnProtocolLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Pack)
	{
		return;
	}

	// First press stows backpack into cargo. If the backpack is empty, withdraw cargo.
	if (Pack->DumpAllItems().Num() > 0)
	{
		const TArray<FSkyburnProtocolItemStack> Carried = Pack->DumpAllItems();
		for (const FSkyburnProtocolItemStack& Stack : Carried)
		{
			if (Cargo->AddItem(Stack))
			{
				Pack->RemoveItem(Stack.ItemId, Stack.Quantity);
			}
		}
	}
	else
	{
		const TArray<FSkyburnProtocolItemStack> Stored = Cargo->DumpAllItems();
		for (const FSkyburnProtocolItemStack& Stack : Stored)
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

void AHomesteadOrbitalStationActor::AttachToAnchor(AActor* Anchor, ESkyburnProtocolHomeTier Tier)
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
		const float Scale = (Tier == ESkyburnProtocolHomeTier::T4) ? 12.f : 8.f;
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
