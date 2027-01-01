// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolSaveGame.generated.h"

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolSavedItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	ESkyburnProtocolRaidRarity RaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	ESkyburnProtocolProgressionTier ProgressionTier = ESkyburnProtocolProgressionTier::Common;

	FSkyburnProtocolItemStack ToStack() const
	{
		FSkyburnProtocolItemStack Stack;
		Stack.ItemId = ItemId;
		Stack.Quantity = Quantity;
		Stack.RaidRarity = RaidRarity;
		Stack.ProgressionTier = ProgressionTier;
		return Stack;
	}

	static FSkyburnProtocolSavedItem FromStack(const FSkyburnProtocolItemStack& Stack)
	{
		FSkyburnProtocolSavedItem Saved;
		Saved.ItemId = Stack.ItemId;
		Saved.Quantity = Stack.Quantity;
		Saved.RaidRarity = Stack.RaidRarity;
		Saved.ProgressionTier = Stack.ProgressionTier;
		return Saved;
	}
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolPlayerSave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FString PlayerKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 Currency = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	ESkyburnProtocolShipId OwnedShip = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	ESkyburnProtocolHomeTier HomeTier = ESkyburnProtocolHomeTier::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FName HomePlotId = NAME_None;

	/** Items kept after a successful extract. Restored on Haven and Homestead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	TArray<FSkyburnProtocolSavedItem> BankedItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 ConsecutiveDeaths = 0;
};

/** Local SaveGame slot `skyburnprotocol-save-v1`. Swap the backend later without changing callers. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 SaveVersion = 1;

	UPROPERTY()
	TArray<FSkyburnProtocolPlayerSave> Players;
};
