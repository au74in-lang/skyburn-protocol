// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeShipDefinition.generated.h"

UCLASS(BlueprintType)
class DRIFTWAKE_API UDriftwakeShipDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	EDriftwakeShipId ShipId = EDriftwakeShipId::LoanSkiff;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	EDriftwakeProgressionTier Tier = EDriftwakeProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float MaxSpeed = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Acceleration = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Handling = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Hull = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	int32 CargoSlots = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	bool bHasWeapons = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float WeaponDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float EngineStartupSeconds = 4.0f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("DriftwakeShip"), FName(*UEnum::GetValueAsString(ShipId)));
	}
};
