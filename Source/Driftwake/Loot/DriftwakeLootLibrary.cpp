// Copyright Driftwake. All Rights Reserved.

#include "Loot/DriftwakeLootLibrary.h"
#include "Loot/DriftwakeEconomyCatalog.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Characters/DriftwakeCharacter.h"
#include "Framework/DriftwakePlayerState.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Engine/World.h"

const FDriftwakeItemRow* UDriftwakeLootLibrary::FindItemRow(const UObject* WorldContext, FName ItemId)
{
	if (UDriftwakeEconomyCatalog* Economy = UDriftwakeEconomyCatalog::Get(WorldContext))
	{
		if (const FDriftwakeItemRow* Row = Economy->GetItems().FindByPredicate([ItemId](const FDriftwakeItemRow& Item) { return Item.ItemId == ItemId; }))
		{
			return Row;
		}
	}
	if (const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr)
	{
		if (UDriftwakeGameInstance* GI = World->GetGameInstance<UDriftwakeGameInstance>())
		{
			if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
			{
				return Catalog->FindItem(ItemId);
			}
		}
	}
	return nullptr;
}

int32 UDriftwakeLootLibrary::GetMaxStack(const UObject* WorldContext, FName ItemId)
{
	if (const FDriftwakeItemRow* Row = FindItemRow(WorldContext, ItemId))
	{
		return FMath::Max(1, Row->MaxStack);
	}
	return 1;
}

EDriftwakeRaidRarity UDriftwakeLootLibrary::RollRaidRarity(const UObject* WorldContext, EDriftwakeLootContainerType ContainerType)
{
	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(WorldContext);
	const FDriftwakeLootTableRow* Table = Catalog ? Catalog->FindLootTable(ContainerType) : nullptr;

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
	if ((Roll -= Secret) <= 0.f) { return EDriftwakeRaidRarity::Secret; }
	if ((Roll -= Legendary) <= 0.f) { return EDriftwakeRaidRarity::Legendary; }
	if ((Roll -= Epic) <= 0.f) { return EDriftwakeRaidRarity::Epic; }
	if ((Roll -= Rare) <= 0.f) { return EDriftwakeRaidRarity::Rare; }
	if ((Roll -= Uncommon) <= 0.f) { return EDriftwakeRaidRarity::Uncommon; }
	return EDriftwakeRaidRarity::Common;
}

TArray<FDriftwakeItemStack> UDriftwakeLootLibrary::RollContainerLoot(const UObject* WorldContext, EDriftwakeLootContainerType ContainerType)
{
	TArray<FDriftwakeItemStack> Result;
	if (ContainerType == EDriftwakeLootContainerType::DeathBag)
	{
		return Result;
	}

	UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(WorldContext);
	const FDriftwakeLootTableRow* Table = Catalog ? Catalog->FindLootTable(ContainerType) : nullptr;
	const int32 MinRolls = Table ? Table->MinRolls : 1;
	const int32 MaxRolls = Table ? FMath::Max(MinRolls, Table->MaxRolls) : 2;
	const float GearChance = Table ? Table->GearChance : 0.34f;
	const int32 Rolls = FMath::RandRange(MinRolls, MaxRolls);

	TArray<FDriftwakeItemRow> Pool;
	if (Catalog)
	{
		Pool = Catalog->GetItems();
	}

	for (int32 RollIndex = 0; RollIndex < Rolls; ++RollIndex)
	{
		const EDriftwakeRaidRarity Rarity = RollRaidRarity(WorldContext, ContainerType);
		const bool bGear = FMath::FRand() < GearChance;

		TArray<const FDriftwakeItemRow*> Matches;
		for (const FDriftwakeItemRow& Item : Pool)
		{
			if (!Item.bRaidLoot || Item.DefaultRaidRarity != Rarity)
			{
				continue;
			}
			const bool bIsGear = Item.Category == EDriftwakeItemCategory::Weapon || Item.Category == EDriftwakeItemCategory::Armor;
			if (bGear == bIsGear)
			{
				Matches.Add(&Item);
			}
		}
		if (Matches.Num() == 0)
		{
			for (const FDriftwakeItemRow& Item : Pool)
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

		const FDriftwakeItemRow* Chosen = Matches[FMath::RandRange(0, Matches.Num() - 1)];
		FDriftwakeItemStack Stack;
		Stack.ItemId = Chosen->ItemId;
		Stack.Quantity = (Chosen->MaxStack > 1 && Chosen->Category == EDriftwakeItemCategory::Material) ? FMath::RandRange(1, 3) : 1;
		Stack.RaidRarity = Rarity;
		Stack.ProgressionTier = Chosen->ProgressionTier;
		Result.Add(Stack);
	}

	return Result;
}

ALootContainer* UDriftwakeLootLibrary::SpawnContainer(UObject* WorldContext, EDriftwakeLootContainerType ContainerType, const FVector& Location, const FRotator& Rotation)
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

UInventoryComponent* UDriftwakeLootLibrary::GetPawnInventory(APawn* Pawn)
{
	if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Pawn))
	{
		return Character->GetInventory();
	}
	if (Pawn)
	{
		if (ADriftwakePlayerState* PS = Pawn->GetPlayerState<ADriftwakePlayerState>())
		{
			return PS->GetInventory();
		}
	}
	return nullptr;
}

ADriftwakePlayerState* UDriftwakeLootLibrary::GetDriftwakePlayerState(APawn* Pawn)
{
	return Pawn ? Pawn->GetPlayerState<ADriftwakePlayerState>() : nullptr;
}

bool UDriftwakeLootLibrary::IsWithinInteractRange(const AActor* Actor, const APawn* Pawn, float Range)
{
	if (!Actor || !Pawn)
	{
		return false;
	}
	return FVector::Dist(Actor->GetActorLocation(), Pawn->GetActorLocation()) <= Range;
}

FLinearColor UDriftwakeLootLibrary::NeutralContainerColor()
{
	return FLinearColor(0.35f, 0.34f, 0.32f);
}
