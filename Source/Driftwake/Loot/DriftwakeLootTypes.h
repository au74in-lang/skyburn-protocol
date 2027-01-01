// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeLootTypes.generated.h"

/** World container kinds. Each kind has its own loot table. */
UENUM(BlueprintType)
enum class EDriftwakeLootContainerType : uint8
{
	Crate		UMETA(DisplayName = "Neutral Crate"),
	Locker		UMETA(DisplayName = "Locker"),
	DisplayCase	UMETA(DisplayName = "Display Case"),
	Vault		UMETA(DisplayName = "Vault Terminal"),
	RaiderDrop	UMETA(DisplayName = "Raider Drop"),
	DeathBag	UMETA(DisplayName = "Player Death Bag")
};

UENUM(BlueprintType)
enum class EDriftwakeEquipSlot : uint8
{
	Gun			UMETA(DisplayName = "Gun"),
	Armor		UMETA(DisplayName = "Armor / Shield"),
	Backpack	UMETA(DisplayName = "Backpack")
};

UENUM(BlueprintType)
enum class EDriftwakeInventoryKind : uint8
{
	Backpack	UMETA(DisplayName = "Backpack"),
	ShipCargo	UMETA(DisplayName = "Ship Cargo"),
	Homestead	UMETA(DisplayName = "Homestead Stash")
};

UENUM(BlueprintType)
enum class EDriftwakeBusinessKind : uint8
{
	Shipping	UMETA(DisplayName = "Shipping Station"),
	Refinery	UMETA(DisplayName = "Refinery"),
	YardShop	UMETA(DisplayName = "Yard Shop")
};

UENUM(BlueprintType)
enum class EDriftwakeResearchNode : uint8
{
	Guns			UMETA(DisplayName = "Guns"),
	Armor			UMETA(DisplayName = "Armor"),
	ShipWeapons		UMETA(DisplayName = "Ship Weapons"),
	Shields			UMETA(DisplayName = "Shields"),
	Engines			UMETA(DisplayName = "Engines"),
	Cargo			UMETA(DisplayName = "Cargo"),
	Defenses		UMETA(DisplayName = "Defenses"),
	Business		UMETA(DisplayName = "Business")
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeLootTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	EDriftwakeLootContainerType ContainerType = EDriftwakeLootContainerType::Crate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	bool bRich = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightSecret = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightLegendary = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightEpic = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightRare = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightUncommon = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float WeightCommon = 540.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float GearChance = 0.34f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	int32 MinRolls = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	int32 MaxRolls = 2;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakePlotRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	FName PlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	FName Size = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	FName RaidRisk = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	bool bBusiness = false;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeHomeTierCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	EDriftwakeHomeTier Tier = EDriftwakeHomeTier::T1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	int32 Cost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	bool bAddsOrbitalStation = false;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeResearchCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	EDriftwakeResearchNode Node = EDriftwakeResearchNode::Guns;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	int32 Rank = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	int32 ScripCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	FName MaterialId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	int32 MaterialQty = 1;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeBusinessRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	EDriftwakeBusinessKind Kind = EDriftwakeBusinessKind::Shipping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	int32 BuildCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float IncomeRank1 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float IncomeRank2 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float IncomeRank3 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float IncomeRank4 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float PendingCap = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	float OfflineCatchupSeconds = 600.f;

	float IncomeForRank(int32 Rank) const
	{
		switch (FMath::Clamp(Rank, 1, 4))
		{
		case 2: return IncomeRank2;
		case 3: return IncomeRank3;
		case 4: return IncomeRank4;
		default: return IncomeRank1;
		}
	}
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeDefenseCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense")
	FName DefenseId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense")
	int32 MaxLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defense")
	int32 Cost = 0;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeRefineRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	FName InputA = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	int32 InputAQty = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	FName InputB = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	int32 InputBQty = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	FName OutputId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refine")
	int32 OutputValue = 0;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeCosmeticRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FName CosmeticId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FName Slot = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	bool bSecretUnlock = false;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeCasinoPayoutRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	EDriftwakeCasinoGame Game = EDriftwakeCasinoGame::Roulette;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetLow = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetHigh = 25;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float PrimaryPayout = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float SecondaryPayout = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float TertiaryPayout = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float SpecialPayout = 2.5f;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeRichRarityRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	EDriftwakeRaidRarity RaidRarity = EDriftwakeRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	float DropWeight = 1.f;
};

namespace DriftwakeLootConstants
{
	constexpr int32 HomesteadStashSize = 40;
	constexpr int32 MaxTransferQuantity = 99;
	constexpr float InteractRange = 320.f;
	constexpr float TransferCooldownSeconds = 0.08f;
	constexpr int32 MaxRpcQuantity = 99;
}
