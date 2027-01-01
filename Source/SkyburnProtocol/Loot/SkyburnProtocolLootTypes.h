// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolLootTypes.generated.h"

/** World container kinds. Each kind has its own loot table. */
UENUM(BlueprintType)
enum class ESkyburnProtocolLootContainerType : uint8
{
	Crate		UMETA(DisplayName = "Neutral Crate"),
	Locker		UMETA(DisplayName = "Locker"),
	DisplayCase	UMETA(DisplayName = "Display Case"),
	Vault		UMETA(DisplayName = "Vault Terminal"),
	RaiderDrop	UMETA(DisplayName = "Skyburn Drop"),
	DeathBag	UMETA(DisplayName = "Player Death Bag")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolEquipSlot : uint8
{
	Gun			UMETA(DisplayName = "Gun"),
	Armor		UMETA(DisplayName = "Armor / Shield"),
	Backpack	UMETA(DisplayName = "Backpack"),
	Secondary	UMETA(DisplayName = "Secondary Gun"),
	Helmet		UMETA(DisplayName = "Helmet"),
	Rig			UMETA(DisplayName = "Rig"),
	Melee		UMETA(DisplayName = "Melee"),
	Gadget		UMETA(DisplayName = "Gadget")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolInventoryKind : uint8
{
	Backpack	UMETA(DisplayName = "Backpack"),
	ShipCargo	UMETA(DisplayName = "Ship Cargo"),
	Homestead	UMETA(DisplayName = "Homestead Stash"),
	Loot		UMETA(DisplayName = "Loot Container")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolBusinessKind : uint8
{
	Shipping	UMETA(DisplayName = "Shipping Station"),
	Refinery	UMETA(DisplayName = "Refinery"),
	YardShop	UMETA(DisplayName = "Yard Shop")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolResearchNode : uint8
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
struct SKYBURNPROTOCOL_API FSkyburnProtocolLootTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	ESkyburnProtocolLootContainerType ContainerType = ESkyburnProtocolLootContainerType::Crate;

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
struct SKYBURNPROTOCOL_API FSkyburnProtocolPlotRow : public FTableRowBase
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
struct SKYBURNPROTOCOL_API FSkyburnProtocolHomeTierCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	ESkyburnProtocolHomeTier Tier = ESkyburnProtocolHomeTier::T1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	int32 Cost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	bool bAddsOrbitalStation = false;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolResearchCostRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	ESkyburnProtocolResearchNode Node = ESkyburnProtocolResearchNode::Guns;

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
struct SKYBURNPROTOCOL_API FSkyburnProtocolBusinessRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	ESkyburnProtocolBusinessKind Kind = ESkyburnProtocolBusinessKind::Shipping;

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
struct SKYBURNPROTOCOL_API FSkyburnProtocolDefenseCostRow : public FTableRowBase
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
struct SKYBURNPROTOCOL_API FSkyburnProtocolRefineRow : public FTableRowBase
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
struct SKYBURNPROTOCOL_API FSkyburnProtocolCosmeticRow : public FTableRowBase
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
struct SKYBURNPROTOCOL_API FSkyburnProtocolCasinoPayoutRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Roulette;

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
struct SKYBURNPROTOCOL_API FSkyburnProtocolRichRarityRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	ESkyburnProtocolRaidRarity RaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	float DropWeight = 1.f;
};

namespace SkyburnProtocolLootConstants
{
	constexpr int32 HomesteadStashSize = 40;
	constexpr int32 MaxInventorySlots = 400;
	constexpr int32 MaxTransferQuantity = 999;
	constexpr float InteractRange = 320.f;
	constexpr float TransferCooldownSeconds = 0.08f;
	constexpr int32 MaxRpcQuantity = 999;
}
