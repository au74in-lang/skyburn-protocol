// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeSaveGame.generated.h"

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeSavedItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	EDriftwakeRaidRarity RaidRarity = EDriftwakeRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	EDriftwakeProgressionTier ProgressionTier = EDriftwakeProgressionTier::Common;

	FDriftwakeItemStack ToStack() const
	{
		FDriftwakeItemStack Stack;
		Stack.ItemId = ItemId;
		Stack.Quantity = Quantity;
		Stack.RaidRarity = RaidRarity;
		Stack.ProgressionTier = ProgressionTier;
		return Stack;
	}

	static FDriftwakeSavedItem FromStack(const FDriftwakeItemStack& Stack)
	{
		FDriftwakeSavedItem Saved;
		Saved.ItemId = Stack.ItemId;
		Saved.Quantity = Stack.Quantity;
		Saved.RaidRarity = Stack.RaidRarity;
		Saved.ProgressionTier = Stack.ProgressionTier;
		return Saved;
	}
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakePlayerSave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FString PlayerKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 Currency = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	EDriftwakeShipId OwnedShip = EDriftwakeShipId::LoanSkiff;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	EDriftwakeHomeTier HomeTier = EDriftwakeHomeTier::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FName HomePlotId = NAME_None;

	/** Items kept after a successful extract. Restored on Haven and Homestead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	TArray<FDriftwakeSavedItem> BankedItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 ConsecutiveDeaths = 0;
};

/** Local SaveGame slot `driftwake-save-v1`. Swap the backend later without changing callers. */
UCLASS()
class DRIFTWAKE_API UDriftwakeSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 SaveVersion = 1;

	UPROPERTY()
	TArray<FDriftwakePlayerSave> Players;
};
