// Copyright Driftwake. All Rights Reserved.

#include "Loot/DriftwakePlayerEconomyComponent.h"
#include "Loot/DriftwakeEconomyCatalog.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakePlayerState.h"
#include "Net/UnrealNetwork.h"

UDriftwakePlayerEconomyComponent::UDriftwakePlayerEconomyComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UDriftwakePlayerEconomyComponent::BeginPlay()
{
	Super::BeginPlay();
	if (ResearchRanks.Num() != 8)
	{
		ResearchRanks.Init(0, 8);
	}
	if (!HomesteadStash && GetOwner() && GetOwner()->HasAuthority())
	{
		HomesteadStash = NewObject<UInventoryComponent>(this, TEXT("HomesteadStash"));
		HomesteadStash->SetIsReplicated(true);
		HomesteadStash->RegisterComponent();
	}
	if (HomesteadStash)
	{
		HomesteadStash->SetInventoryKind(EDriftwakeInventoryKind::Homestead);
		if (GetOwner() && GetOwner()->HasAuthority())
		{
			HomesteadStash->SetCapacity(DriftwakeLootConstants::HomesteadStashSize);
		}
	}
}

void UDriftwakePlayerEconomyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UDriftwakePlayerEconomyComponent, ResearchRanks, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDriftwakePlayerEconomyComponent, OwnedCosmetics, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UDriftwakePlayerEconomyComponent, HomesteadStash, COND_OwnerOnly);
}

UDriftwakePlayerEconomyComponent* UDriftwakePlayerEconomyComponent::FindOrAdd(ADriftwakePlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return nullptr;
	}
	if (UDriftwakePlayerEconomyComponent* Existing = PlayerState->FindComponentByClass<UDriftwakePlayerEconomyComponent>())
	{
		return Existing;
	}
	if (!PlayerState->HasAuthority())
	{
		return nullptr;
	}

	UDriftwakePlayerEconomyComponent* Created = NewObject<UDriftwakePlayerEconomyComponent>(PlayerState, TEXT("PlayerEconomy"));
	Created->SetIsReplicated(true);
	PlayerState->AddInstanceComponent(Created);
	Created->RegisterComponent();
	if (!Created->HomesteadStash)
	{
		Created->HomesteadStash = NewObject<UInventoryComponent>(Created, TEXT("HomesteadStash"));
		Created->HomesteadStash->SetIsReplicated(true);
		Created->HomesteadStash->RegisterComponent();
	}
	if (Created->HomesteadStash)
	{
		Created->HomesteadStash->SetInventoryKind(EDriftwakeInventoryKind::Homestead);
		Created->HomesteadStash->SetCapacity(DriftwakeLootConstants::HomesteadStashSize);
	}
	return Created;
}

ADriftwakePlayerState* UDriftwakePlayerEconomyComponent::GetDriftwakePS() const
{
	return Cast<ADriftwakePlayerState>(GetOwner());
}

int32 UDriftwakePlayerEconomyComponent::GetResearchRank(EDriftwakeResearchNode Node) const
{
	const int32 Index = static_cast<int32>(Node);
	return ResearchRanks.IsValidIndex(Index) ? ResearchRanks[Index] : 0;
}

bool UDriftwakePlayerEconomyComponent::SpendMaterials(FName ItemId, int32 Quantity)
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || ItemId.IsNone() || Quantity <= 0)
	{
		return Quantity <= 0;
	}
	UInventoryComponent* Inventory = PS->GetInventory();
	UInventoryComponent* Stash = HomesteadStash;
	const int32 InInv = Inventory ? Inventory->CountItem(ItemId) : 0;
	const int32 InStash = Stash ? Stash->CountItem(ItemId) : 0;
	if (InInv + InStash < Quantity)
	{
		return false;
	}
	int32 Remaining = Quantity;
	if (Inventory && InInv > 0)
	{
		const int32 Take = FMath::Min(InInv, Remaining);
		if (!Inventory->RemoveItem(ItemId, Take))
		{
			return false;
		}
		Remaining -= Take;
	}
	if (Remaining > 0 && Stash)
	{
		return Stash->RemoveItem(ItemId, Remaining);
	}
	return Remaining == 0;
}

bool UDriftwakePlayerEconomyComponent::TryBuyResearch(EDriftwakeResearchNode Node)
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || !PS->HasAuthority())
	{
		return false;
	}
	if (ResearchRanks.Num() != 8)
	{
		ResearchRanks.Init(0, 8);
	}

	const int32 NextRank = GetResearchRank(Node) + 1;
	if (NextRank > 4)
	{
		return false;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeResearchCostRow* Cost = Catalog ? Catalog->FindResearchCost(Node, NextRank) : nullptr;
	if (!Cost)
	{
		return false;
	}
	if (PS->GetCurrency() < Cost->ScripCost)
	{
		return false;
	}
	if (!SpendMaterials(Cost->MaterialId, Cost->MaterialQty))
	{
		return false;
	}
	if (!PS->SpendCurrency(Cost->ScripCost))
	{
		return false;
	}

	ResearchRanks[static_cast<int32>(Node)] = NextRank;
	return true;
}

bool UDriftwakePlayerEconomyComponent::TryUpgradeHome()
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || !PS->HasAuthority() || !PS->IsHomeowner())
	{
		return false;
	}

	const EDriftwakeHomeTier Current = PS->GetHomeTier();
	EDriftwakeHomeTier Next = EDriftwakeHomeTier::None;
	switch (Current)
	{
	case EDriftwakeHomeTier::T1: Next = EDriftwakeHomeTier::T2; break;
	case EDriftwakeHomeTier::T2: Next = EDriftwakeHomeTier::T3; break;
	case EDriftwakeHomeTier::T3: Next = EDriftwakeHomeTier::T4; break;
	default: return false;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeHomeTierCostRow* Cost = Catalog ? Catalog->FindHomeTierCost(Next) : nullptr;
	if (!Cost || !PS->SpendCurrency(Cost->Cost))
	{
		return false;
	}
	PS->SetHomeTier(Next);
	return true;
}

bool UDriftwakePlayerEconomyComponent::TryBuyShip(EDriftwakeShipId ShipId)
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || !PS->HasAuthority() || ShipId == EDriftwakeShipId::LoanSkiff)
	{
		return false;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeShipRow* Row = Catalog ? Catalog->FindShipPrice(ShipId) : nullptr;
	if (!Row || Row->Price <= 0)
	{
		return false;
	}
	if (!PS->SpendCurrency(Row->Price))
	{
		return false;
	}
	PS->SetOwnedShip(ShipId);
	return true;
}

bool UDriftwakePlayerEconomyComponent::TryBuyCosmetic(FName CosmeticId)
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || !PS->HasAuthority() || CosmeticId.IsNone())
	{
		return false;
	}
	if (OwnsCosmetic(CosmeticId))
	{
		return true;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const FDriftwakeCosmeticRow* Row = Catalog ? Catalog->FindCosmetic(CosmeticId) : nullptr;
	if (!Row)
	{
		return false;
	}
	if (Row->bSecretUnlock)
	{
		return false;
	}
	if (Row->Price > 0 && !PS->SpendCurrency(Row->Price))
	{
		return false;
	}
	OwnedCosmetics.AddUnique(CosmeticId);
	return true;
}

bool UDriftwakePlayerEconomyComponent::TrySellItem(FName ItemId, int32 Quantity)
{
	ADriftwakePlayerState* PS = GetDriftwakePS();
	if (!PS || !PS->HasAuthority() || Quantity <= 0)
	{
		return false;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(this);
	const int32 Unit = Catalog ? Catalog->GetItemSellPrice(ItemId) : 0;
	if (Unit <= 0)
	{
		return false;
	}

	UInventoryComponent* Inventory = PS->GetInventory();
	if (!Inventory || Inventory->CountItem(ItemId) < Quantity)
	{
		return false;
	}
	if (!Inventory->RemoveItem(ItemId, Quantity))
	{
		return false;
	}
	PS->AddCurrency(Unit * Quantity);
	return true;
}

bool UDriftwakePlayerEconomyComponent::OwnsCosmetic(FName CosmeticId) const
{
	return OwnedCosmetics.Contains(CosmeticId);
}

void UDriftwakePlayerEconomyComponent::UnlockSecretCosmeticForItem(FName ItemId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (ItemId == TEXT("voidheart"))
	{
		OwnedCosmetics.AddUnique(TEXT("secret-voidheart"));
	}
	else if (ItemId == TEXT("prismseed"))
	{
		OwnedCosmetics.AddUnique(TEXT("secret-prismseed"));
	}
	else if (ItemId == TEXT("echomask"))
	{
		OwnedCosmetics.AddUnique(TEXT("secret-echomask"));
	}
}
