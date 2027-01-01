// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolRarityDefinition.generated.h"

UCLASS(BlueprintType)
class SKYBURNPROTOCOL_API USkyburnProtocolRarityDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	ESkyburnProtocolRaidRarity RaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	float DropWeight = 1.f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("SkyburnProtocolRarity"), FName(*UEnum::GetValueAsString(RaidRarity)));
	}
};
