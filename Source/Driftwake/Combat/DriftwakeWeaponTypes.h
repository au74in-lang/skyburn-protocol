// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeWeaponTypes.generated.h"

UENUM(BlueprintType)
enum class EDriftwakeFireMode : uint8
{
	Hitscan		UMETA(DisplayName = "Hitscan"),
	Projectile	UMETA(DisplayName = "Projectile")
};

/** Runtime gun stats. Catalog rows stay on FDriftwakeItemRow; this adds feel. */
USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeWeaponStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Damage = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	int32 MagazineSize = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float FireDelay = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Range = 12000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EDriftwakeFireMode FireMode = EDriftwakeFireMode::Hitscan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float HipSpreadDegrees = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float ADSSpreadDegrees = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float RecoilPitch = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float RecoilYaw = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float ProjectileSpeed = 18000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float NoiseRange = 4200.f;
};

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeCasinoPayoutRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FName GameId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetSmall = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetLarge = 25;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float ColorPayout = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float GreenPayout = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float ThreeKindPayout = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float RelicThreePayout = 16.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float TwoKindPayout = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float BlackjackWin = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float BlackjackNatural = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float DiceHighLow = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float DiceSeven = 4.f;
};
