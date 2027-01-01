// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolShipDefinition.generated.h"

UCLASS(BlueprintType)
class SKYBURNPROTOCOL_API USkyburnProtocolShipDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolProgressionTier Tier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float MaxSpeed = 5200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Acceleration = 3800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Handling = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Hull = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	int32 CargoSlots = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	bool bHasWeapons = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float WeaponDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float EngineStartupSeconds = 4.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Shield = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float BoostSpeed = 10000.f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("SkyburnProtocolShip"), FName(*UEnum::GetValueAsString(ShipId)));
	}
};
