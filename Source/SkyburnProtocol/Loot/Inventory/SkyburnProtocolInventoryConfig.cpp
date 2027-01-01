// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "SkyburnProtocol.h"

FSkyburnProtocolInventorySizes USkyburnProtocolInventoryConfig::Sizes;
bool USkyburnProtocolInventoryConfig::bLoaded = false;

namespace
{
	int32 ReadIntField(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, int32 Fallback)
	{
		if (!Obj.IsValid())
		{
			return Fallback;
		}
		double Value = 0.0;
		if (Obj->TryGetNumberField(Field, Value))
		{
			return FMath::Max(0, FMath::RoundToInt(Value));
		}
		return Fallback;
	}

	int32 ReadTierField(const TSharedPtr<FJsonObject>& Root, const TCHAR* ObjectName, const TCHAR* TierName, int32 Fallback)
	{
		if (!Root.IsValid())
		{
			return Fallback;
		}
		const TSharedPtr<FJsonObject>* Nested = nullptr;
		if (Root->TryGetObjectField(ObjectName, Nested) && Nested && Nested->IsValid())
		{
			return ReadIntField(*Nested, TierName, Fallback);
		}
		return Fallback;
	}
}

void USkyburnProtocolInventoryConfig::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;
	Sizes = FSkyburnProtocolInventorySizes();

	const FString Path = FPaths::ProjectContentDir() / TEXT("Data") / TEXT("InventorySizes.json");
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogSkyburnProtocol, Log, TEXT("InventorySizes.json missing; using built-in inventory defaults."));
		return;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogSkyburnProtocol, Warning, TEXT("InventorySizes.json failed to parse; using built-in inventory defaults."));
		return;
	}

	Sizes.Pockets = FMath::Max(1, ReadIntField(Root, TEXT("pockets"), Sizes.Pockets));
	Sizes.BackpackBonusCommon = ReadTierField(Root, TEXT("backpackBonus"), TEXT("Common"), Sizes.BackpackBonusCommon);
	Sizes.BackpackBonusUncommon = ReadTierField(Root, TEXT("backpackBonus"), TEXT("Uncommon"), Sizes.BackpackBonusUncommon);
	Sizes.BackpackBonusEpic = ReadTierField(Root, TEXT("backpackBonus"), TEXT("Epic"), Sizes.BackpackBonusEpic);
	Sizes.BackpackBonusLegendary = ReadTierField(Root, TEXT("backpackBonus"), TEXT("Legendary"), Sizes.BackpackBonusLegendary);
	Sizes.ShipStorageCommon = ReadTierField(Root, TEXT("shipStorage"), TEXT("Common"), Sizes.ShipStorageCommon);
	Sizes.ShipStorageUncommon = ReadTierField(Root, TEXT("shipStorage"), TEXT("Uncommon"), Sizes.ShipStorageUncommon);
	Sizes.ShipStorageEpic = ReadTierField(Root, TEXT("shipStorage"), TEXT("Epic"), Sizes.ShipStorageEpic);
	Sizes.ShipStorageLegendary = ReadTierField(Root, TEXT("shipStorage"), TEXT("Legendary"), Sizes.ShipStorageLegendary);
	Sizes.ShipCargoCommon = ReadTierField(Root, TEXT("shipCargo"), TEXT("Common"), Sizes.ShipCargoCommon);
	Sizes.ShipCargoUncommon = ReadTierField(Root, TEXT("shipCargo"), TEXT("Uncommon"), Sizes.ShipCargoUncommon);
	Sizes.ShipCargoEpic = ReadTierField(Root, TEXT("shipCargo"), TEXT("Epic"), Sizes.ShipCargoEpic);
	Sizes.ShipCargoLegendary = ReadTierField(Root, TEXT("shipCargo"), TEXT("Legendary"), Sizes.ShipCargoLegendary);
	Sizes.StashCommon = ReadTierField(Root, TEXT("stash"), TEXT("Common"), Sizes.StashCommon);
	Sizes.StashUncommon = ReadTierField(Root, TEXT("stash"), TEXT("Uncommon"), Sizes.StashUncommon);
	Sizes.StashEpic = ReadTierField(Root, TEXT("stash"), TEXT("Epic"), Sizes.StashEpic);
	Sizes.StashLegendary = ReadTierField(Root, TEXT("stash"), TEXT("Legendary"), Sizes.StashLegendary);
	Sizes.LootSlots = FMath::Max(1, ReadIntField(Root, TEXT("lootSlots"), Sizes.LootSlots));
	Sizes.MaxPlateSlots = FMath::Clamp(ReadIntField(Root, TEXT("maxPlateSlots"), Sizes.MaxPlateSlots), 1, 8);

	const TSharedPtr<FJsonObject>* Loan = nullptr;
	if (Root->TryGetObjectField(TEXT("loanSkiff"), Loan) && Loan && Loan->IsValid())
	{
		Sizes.LoanSkiffStorage = FMath::Max(1, ReadIntField(*Loan, TEXT("storage"), Sizes.LoanSkiffStorage));
		Sizes.LoanSkiffCargo = FMath::Max(1, ReadIntField(*Loan, TEXT("cargo"), Sizes.LoanSkiffCargo));
	}
}

const FSkyburnProtocolInventorySizes& USkyburnProtocolInventoryConfig::GetSizes()
{
	EnsureLoaded();
	return Sizes;
}

int32 USkyburnProtocolInventoryConfig::BackpackBonusForTier(ESkyburnProtocolProgressionTier Tier)
{
	EnsureLoaded();
	switch (Tier)
	{
	case ESkyburnProtocolProgressionTier::Uncommon: return Sizes.BackpackBonusUncommon;
	case ESkyburnProtocolProgressionTier::Epic: return Sizes.BackpackBonusEpic;
	case ESkyburnProtocolProgressionTier::Legendary: return Sizes.BackpackBonusLegendary;
	default: return Sizes.BackpackBonusCommon;
	}
}

int32 USkyburnProtocolInventoryConfig::ShipStorageFor(ESkyburnProtocolShipId ShipId, ESkyburnProtocolProgressionTier Tier)
{
	EnsureLoaded();
	if (ShipId == ESkyburnProtocolShipId::LoanSkiff)
	{
		return Sizes.LoanSkiffStorage;
	}
	switch (Tier)
	{
	case ESkyburnProtocolProgressionTier::Uncommon: return Sizes.ShipStorageUncommon;
	case ESkyburnProtocolProgressionTier::Epic: return Sizes.ShipStorageEpic;
	case ESkyburnProtocolProgressionTier::Legendary: return Sizes.ShipStorageLegendary;
	default: return Sizes.ShipStorageCommon;
	}
}

int32 USkyburnProtocolInventoryConfig::ShipCargoFor(ESkyburnProtocolShipId ShipId, ESkyburnProtocolProgressionTier Tier)
{
	EnsureLoaded();
	if (ShipId == ESkyburnProtocolShipId::LoanSkiff)
	{
		return Sizes.LoanSkiffCargo;
	}
	switch (Tier)
	{
	case ESkyburnProtocolProgressionTier::Uncommon: return Sizes.ShipCargoUncommon;
	case ESkyburnProtocolProgressionTier::Epic: return Sizes.ShipCargoEpic;
	case ESkyburnProtocolProgressionTier::Legendary: return Sizes.ShipCargoLegendary;
	default: return Sizes.ShipCargoCommon;
	}
}

int32 USkyburnProtocolInventoryConfig::StashForHomeTier(ESkyburnProtocolHomeTier HomeTier)
{
	EnsureLoaded();
	switch (HomeTier)
	{
	case ESkyburnProtocolHomeTier::T2: return Sizes.StashUncommon;
	case ESkyburnProtocolHomeTier::T3: return Sizes.StashEpic;
	case ESkyburnProtocolHomeTier::T4: return Sizes.StashLegendary;
	default: return Sizes.StashCommon;
	}
}

int32 USkyburnProtocolInventoryConfig::CarryCapacity(bool bHasBackpack, ESkyburnProtocolProgressionTier BackpackTier)
{
	EnsureLoaded();
	int32 Capacity = Sizes.Pockets;
	if (bHasBackpack)
	{
		Capacity += BackpackBonusForTier(BackpackTier);
	}
	return FMath::Max(1, Capacity);
}

int32 USkyburnProtocolInventoryConfig::MaxGridSlots()
{
	EnsureLoaded();
	return FMath::Max3(Sizes.StashLegendary, Sizes.ShipStorageLegendary, Sizes.Pockets + Sizes.BackpackBonusLegendary);
}
