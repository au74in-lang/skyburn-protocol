// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolInventoryConfig.generated.h"

/** Data-driven carry, stash, and ship hold sizes. Loaded from Content/Data/InventorySizes.json. */
USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolInventorySizes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 Pockets = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 BackpackBonusCommon = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 BackpackBonusUncommon = 18;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 BackpackBonusEpic = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 BackpackBonusLegendary = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipStorageCommon = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipStorageUncommon = 18;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipStorageEpic = 28;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipStorageLegendary = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipCargoCommon = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipCargoUncommon = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipCargoEpic = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 ShipCargoLegendary = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 LoanSkiffStorage = 14;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 LoanSkiffCargo = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 StashCommon = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 StashUncommon = 150;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 StashEpic = 250;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 StashLegendary = 400;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 LootSlots = 16;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 MaxPlateSlots = 4;
};

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolInventoryConfig : public UObject
{
	GENERATED_BODY()

public:
	static const FSkyburnProtocolInventorySizes& GetSizes();
	static int32 BackpackBonusForTier(ESkyburnProtocolProgressionTier Tier);
	static int32 ShipStorageFor(ESkyburnProtocolShipId ShipId, ESkyburnProtocolProgressionTier Tier);
	static int32 ShipCargoFor(ESkyburnProtocolShipId ShipId, ESkyburnProtocolProgressionTier Tier);
	static int32 StashForHomeTier(ESkyburnProtocolHomeTier HomeTier);
	static int32 CarryCapacity(bool bHasBackpack, ESkyburnProtocolProgressionTier BackpackTier);
	static int32 MaxGridSlots();

private:
	static void EnsureLoaded();
	static FSkyburnProtocolInventorySizes Sizes;
	static bool bLoaded;
};
