// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolItemDefinition.generated.h"

UCLASS(BlueprintType)
class SKYBURNPROTOCOL_API USkyburnProtocolItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolItemCategory Category = ESkyburnProtocolItemCategory::Material;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolRaidRarity DefaultRaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolProgressionTier ProgressionTier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MaxStack = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 VendorValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ShieldBars = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bRaidLoot = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MagazineSize = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ArmorTier = 0;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("SkyburnProtocolItem"), ItemId.IsNone() ? GetFName() : ItemId);
	}
};
