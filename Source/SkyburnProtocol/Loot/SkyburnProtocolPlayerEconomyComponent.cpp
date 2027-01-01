// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Net/UnrealNetwork.h"

USkyburnProtocolPlayerEconomyComponent::USkyburnProtocolPlayerEconomyComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void USkyburnProtocolPlayerEconomyComponent::BeginPlay()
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
		HomesteadStash->SetInventoryKind(ESkyburnProtocolInventoryKind::Homestead);
		if (GetOwner() && GetOwner()->HasAuthority())
		{
			const ASkyburnProtocolPlayerState* PS = Cast<ASkyburnProtocolPlayerState>(GetOwner());
			const ESkyburnProtocolHomeTier Tier = PS ? PS->GetHomeTier() : ESkyburnProtocolHomeTier::None;
			HomesteadStash->SetCapacity(USkyburnProtocolInventoryConfig::StashForHomeTier(Tier));
		}
	}
}

void USkyburnProtocolPlayerEconomyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(USkyburnProtocolPlayerEconomyComponent, ResearchRanks, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USkyburnProtocolPlayerEconomyComponent, OwnedCosmetics, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USkyburnProtocolPlayerEconomyComponent, HomesteadStash, COND_OwnerOnly);
}

USkyburnProtocolPlayerEconomyComponent* USkyburnProtocolPlayerEconomyComponent::FindOrAdd(ASkyburnProtocolPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return nullptr;
	}
	if (USkyburnProtocolPlayerEconomyComponent* Existing = PlayerState->FindComponentByClass<USkyburnProtocolPlayerEconomyComponent>())
	{
		return Existing;
	}
	if (!PlayerState->HasAuthority())
	{
		return nullptr;
	}

	USkyburnProtocolPlayerEconomyComponent* Created = NewObject<USkyburnProtocolPlayerEconomyComponent>(PlayerState, TEXT("PlayerEconomy"));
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
		Created->HomesteadStash->SetInventoryKind(ESkyburnProtocolInventoryKind::Homestead);
		Created->HomesteadStash->SetCapacity(USkyburnProtocolInventoryConfig::StashForHomeTier(PlayerState->GetHomeTier()));
	}
	return Created;
}

ASkyburnProtocolPlayerState* USkyburnProtocolPlayerEconomyComponent::GetSkyburnProtocolPS() const
{
	return Cast<ASkyburnProtocolPlayerState>(GetOwner());
}

void USkyburnProtocolPlayerEconomyComponent::RefreshStashCapacity()
{
	if (!HomesteadStash || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	HomesteadStash->SetCapacity(USkyburnProtocolInventoryConfig::StashForHomeTier(PS ? PS->GetHomeTier() : ESkyburnProtocolHomeTier::None));
}

int32 USkyburnProtocolPlayerEconomyComponent::GetResearchRank(ESkyburnProtocolResearchNode Node) const
{
	const int32 Index = static_cast<int32>(Node);
	return ResearchRanks.IsValidIndex(Index) ? ResearchRanks[Index] : 0;
}

bool USkyburnProtocolPlayerEconomyComponent::SpendMaterials(FName ItemId, int32 Quantity)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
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

bool USkyburnProtocolPlayerEconomyComponent::TryBuyResearch(ESkyburnProtocolResearchNode Node)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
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

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolResearchCostRow* Cost = Catalog ? Catalog->FindResearchCost(Node, NextRank) : nullptr;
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
	if (Node == ESkyburnProtocolResearchNode::Armor)
	{
		if (UInventoryComponent* Pack = PS->GetInventory())
		{
			Pack->GrantVest(NextRank);
		}
	}
	return true;
}

bool USkyburnProtocolPlayerEconomyComponent::TryUpgradeHome()
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	if (!PS || !PS->HasAuthority() || !PS->IsHomeowner())
	{
		return false;
	}

	const ESkyburnProtocolHomeTier Current = PS->GetHomeTier();
	ESkyburnProtocolHomeTier Next = ESkyburnProtocolHomeTier::None;
	switch (Current)
	{
	case ESkyburnProtocolHomeTier::T1: Next = ESkyburnProtocolHomeTier::T2; break;
	case ESkyburnProtocolHomeTier::T2: Next = ESkyburnProtocolHomeTier::T3; break;
	case ESkyburnProtocolHomeTier::T3: Next = ESkyburnProtocolHomeTier::T4; break;
	default: return false;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolHomeTierCostRow* Cost = Catalog ? Catalog->FindHomeTierCost(Next) : nullptr;
	if (!Cost || !PS->SpendCurrency(Cost->Cost))
	{
		return false;
	}
	PS->SetHomeTier(Next);
	return true;
}

bool USkyburnProtocolPlayerEconomyComponent::TryBuyShip(ESkyburnProtocolShipId ShipId)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	if (!PS || !PS->HasAuthority() || ShipId == ESkyburnProtocolShipId::LoanSkiff)
	{
		return false;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolShipRow* Row = Catalog ? Catalog->FindShipPrice(ShipId) : nullptr;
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

bool USkyburnProtocolPlayerEconomyComponent::TryBuyCosmetic(FName CosmeticId)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	if (!PS || !PS->HasAuthority() || CosmeticId.IsNone())
	{
		return false;
	}
	if (OwnsCosmetic(CosmeticId))
	{
		return true;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCosmeticRow* Row = Catalog ? Catalog->FindCosmetic(CosmeticId) : nullptr;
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

bool USkyburnProtocolPlayerEconomyComponent::TryBuyItem(FName ItemId, int32 Quantity)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	if (!PS || !PS->HasAuthority() || Quantity <= 0)
	{
		return false;
	}
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const int32 Unit = Catalog ? Catalog->GetItemSellPrice(ItemId) : 0;
	if (Unit <= 0 || !PS->SpendCurrency(Unit * Quantity))
	{
		return false;
	}
	UInventoryComponent* Inventory = PS->GetInventory();
	FSkyburnProtocolItemStack Stack;
	Stack.ItemId = ItemId;
	Stack.Quantity = Quantity;
	if (!Inventory || !Inventory->AddItem(Stack))
	{
		PS->AddCurrency(Unit * Quantity);
		return false;
	}
	return true;
}

bool USkyburnProtocolPlayerEconomyComponent::TrySellItem(FName ItemId, int32 Quantity)
{
	ASkyburnProtocolPlayerState* PS = GetSkyburnProtocolPS();
	if (!PS || !PS->HasAuthority() || Quantity <= 0)
	{
		return false;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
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

bool USkyburnProtocolPlayerEconomyComponent::OwnsCosmetic(FName CosmeticId) const
{
	return OwnedCosmetics.Contains(CosmeticId);
}

void USkyburnProtocolPlayerEconomyComponent::UnlockSecretCosmeticForItem(FName ItemId)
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
