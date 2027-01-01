// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "SkyburnProtocolWeaponTypes.generated.h"

UENUM(BlueprintType)
enum class ESkyburnProtocolFireMode : uint8
{
	Hitscan		UMETA(DisplayName = "Hitscan"),
	Projectile	UMETA(DisplayName = "Projectile")
};

/** Runtime gun stats. Catalog rows stay on FSkyburnProtocolItemRow; this adds feel. */
USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolWeaponStats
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
	ESkyburnProtocolFireMode FireMode = ESkyburnProtocolFireMode::Hitscan;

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
