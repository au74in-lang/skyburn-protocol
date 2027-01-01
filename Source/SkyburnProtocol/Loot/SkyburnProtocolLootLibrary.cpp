// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Engine/World.h"

const FSkyburnProtocolItemRow* USkyburnProtocolLootLibrary::FindItemRow(const UObject* WorldContext, FName ItemId)
{
	if (USkyburnProtocolEconomyCatalog* Economy = USkyburnProtocolEconomyCatalog::Get(WorldContext))
	{
		if (const FSkyburnProtocolItemRow* Row = Economy->GetItems().FindByPredicate([ItemId](const FSkyburnProtocolItemRow& Item) { return Item.ItemId == ItemId; }))
		{
			return Row;
		}
	}
	if (const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr)
	{
		if (USkyburnProtocolGameInstance* GI = World->GetGameInstance<USkyburnProtocolGameInstance>())
		{
			if (USkyburnProtocolDataCatalog* Catalog = GI->GetCatalog())
			{
				return Catalog->FindItem(ItemId);
			}
		}
	}
	return nullptr;
}

int32 USkyburnProtocolLootLibrary::GetMaxStack(const UObject* WorldContext, FName ItemId)
{
	if (const FSkyburnProtocolItemRow* Row = FindItemRow(WorldContext, ItemId))
	{
		return FMath::Max(1, Row->MaxStack);
	}
	return 1;
}

ESkyburnProtocolRaidRarity USkyburnProtocolLootLibrary::RollRaidRarity(const UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType)
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(WorldContext);
	const FSkyburnProtocolLootTableRow* Table = Catalog ? Catalog->FindLootTable(ContainerType) : nullptr;

	float Secret = 2.f;
	float Legendary = 18.f;
	float Epic = 60.f;
	float Rare = 120.f;
	float Uncommon = 260.f;
	float Common = 540.f;
	if (Table)
	{
		Secret = Table->WeightSecret;
		Legendary = Table->WeightLegendary;
		Epic = Table->WeightEpic;
		Rare = Table->WeightRare;
		Uncommon = Table->WeightUncommon;
		Common = Table->WeightCommon;
	}

	const float Total = FMath::Max(0.0001f, Secret + Legendary + Epic + Rare + Uncommon + Common);
	float Roll = FMath::FRandRange(0.f, Total);
	if ((Roll -= Secret) <= 0.f) { return ESkyburnProtocolRaidRarity::Secret; }
	if ((Roll -= Legendary) <= 0.f) { return ESkyburnProtocolRaidRarity::Legendary; }
	if ((Roll -= Epic) <= 0.f) { return ESkyburnProtocolRaidRarity::Epic; }
	if ((Roll -= Rare) <= 0.f) { return ESkyburnProtocolRaidRarity::Rare; }
	if ((Roll -= Uncommon) <= 0.f) { return ESkyburnProtocolRaidRarity::Uncommon; }
	return ESkyburnProtocolRaidRarity::Common;
}

TArray<FSkyburnProtocolItemStack> USkyburnProtocolLootLibrary::RollContainerLoot(const UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType)
{
	TArray<FSkyburnProtocolItemStack> Result;
	if (ContainerType == ESkyburnProtocolLootContainerType::DeathBag)
	{
		return Result;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(WorldContext);
	const FSkyburnProtocolLootTableRow* Table = Catalog ? Catalog->FindLootTable(ContainerType) : nullptr;
	const int32 MinRolls = Table ? Table->MinRolls : 1;
	const int32 MaxRolls = Table ? FMath::Max(MinRolls, Table->MaxRolls) : 2;
	const float GearChance = Table ? Table->GearChance : 0.34f;
	const int32 Rolls = FMath::RandRange(MinRolls, MaxRolls);

	TArray<FSkyburnProtocolItemRow> Pool;
	if (Catalog)
	{
		Pool = Catalog->GetItems();
	}

	for (int32 RollIndex = 0; RollIndex < Rolls; ++RollIndex)
	{
		const ESkyburnProtocolRaidRarity Rarity = RollRaidRarity(WorldContext, ContainerType);
		const bool bGear = FMath::FRand() < GearChance;

		TArray<const FSkyburnProtocolItemRow*> Matches;
		for (const FSkyburnProtocolItemRow& Item : Pool)
		{
			if (!Item.bRaidLoot || Item.DefaultRaidRarity != Rarity)
			{
				continue;
			}
			const bool bIsGear = Item.Category == ESkyburnProtocolItemCategory::Weapon || Item.Category == ESkyburnProtocolItemCategory::Armor;
			if (bGear == bIsGear)
			{
				Matches.Add(&Item);
			}
		}
		if (Matches.Num() == 0)
		{
			for (const FSkyburnProtocolItemRow& Item : Pool)
			{
				if (Item.bRaidLoot && Item.DefaultRaidRarity == Rarity)
				{
					Matches.Add(&Item);
				}
			}
		}
		if (Matches.Num() == 0)
		{
			continue;
		}

		const FSkyburnProtocolItemRow* Chosen = Matches[FMath::RandRange(0, Matches.Num() - 1)];
		FSkyburnProtocolItemStack Stack;
		Stack.ItemId = Chosen->ItemId;
		Stack.Quantity = (Chosen->MaxStack > 1 && Chosen->Category == ESkyburnProtocolItemCategory::Material) ? FMath::RandRange(1, 3) : 1;
		Stack.RaidRarity = Rarity;
		Stack.ProgressionTier = Chosen->ProgressionTier;
		Result.Add(Stack);
	}

	return Result;
}

ALootContainer* USkyburnProtocolLootLibrary::SpawnContainer(UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType, const FVector& Location, const FRotator& Rotation)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ALootContainer* Container = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), Location, Rotation, Params);
	if (Container)
	{
		Container->SetContainerType(ContainerType);
	}
	return Container;
}

UInventoryComponent* USkyburnProtocolLootLibrary::GetPawnInventory(APawn* Pawn)
{
	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Pawn))
	{
		return Character->GetInventory();
	}
	if (Pawn)
	{
		if (ASkyburnProtocolPlayerState* PS = Pawn->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			return PS->GetInventory();
		}
	}
	return nullptr;
}

ASkyburnProtocolPlayerState* USkyburnProtocolLootLibrary::GetSkyburnProtocolPlayerState(APawn* Pawn)
{
	return Pawn ? Pawn->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
}

bool USkyburnProtocolLootLibrary::IsWithinInteractRange(const AActor* Actor, const APawn* Pawn, float Range)
{
	if (!Actor || !Pawn)
	{
		return false;
	}
	return FVector::Dist(Actor->GetActorLocation(), Pawn->GetActorLocation()) <= Range;
}

FLinearColor USkyburnProtocolLootLibrary::NeutralContainerColor()
{
	return FLinearColor(0.35f, 0.34f, 0.32f);
}
