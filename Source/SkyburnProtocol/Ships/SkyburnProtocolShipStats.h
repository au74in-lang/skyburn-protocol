// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolShipStats.generated.h"

/** Research ranks that modify owned ships. Loan Skiff ignores these. */
USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolShipResearchRanks
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	int32 Weapons = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	int32 Shields = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	int32 Engines = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship")
	int32 Cargo = 0;

	int32 HighestRank() const
	{
		return FMath::Max(FMath::Max(Weapons, Shields), FMath::Max(Engines, Cargo));
	}
};

/** Runtime ship numbers after catalog stats, tier, and research. Speeds are cm/s. */
USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolShipRuntimeStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolProgressionTier Tier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float Hull = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float Shield = 70.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float ShieldRegenPerSecond = 8.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float Acceleration = 3800.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float MaxSpeed = 5200.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float BoostAcceleration = 7800.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float BoostSpeed = 10000.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	int32 CargoSlots = 6;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float EngineStartupSeconds = 4.8f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float Handling = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	bool bHasWeapons = false;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float WeaponDamage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	float FireDelaySeconds = 0.18f;

	UPROPERTY(BlueprintReadOnly, Category = "Ship")
	int32 Price = 0;
};

namespace SkyburnProtocolShipTuning
{
	constexpr float PrototypeToUnreal = 100.f;
	constexpr float AtmosphereCeilingCm = SkyburnProtocolConstants::AtmosphereCeiling * PrototypeToUnreal;
	constexpr float ZoneRadiusCm = SkyburnProtocolConstants::ZoneRadius * PrototypeToUnreal;
	constexpr float LeaveMarginCm = SkyburnProtocolConstants::LeaveMargin * PrototypeToUnreal;
	constexpr float LandMaxAltitudeCm = 2.2f * PrototypeToUnreal;
	constexpr float LandMaxSpeedCms = 12.f * PrototypeToUnreal;
	constexpr float LandMaxSlopeDegrees = 34.f;
	constexpr float ShipClearanceCm = 1.72f * PrototypeToUnreal;
	constexpr float TakeoffGraceSeconds = 0.65f;
	constexpr float ParkedExitHoldSeconds = 0.35f;
	constexpr float BailExitHoldSeconds = 0.55f;
	constexpr float ShieldRegenDelaySeconds = 2.4f;
	constexpr float WarmRestartWindowSeconds = 10.f;
	constexpr float WarmRestartScale = 0.38f;
	constexpr float ChaseRadiusCm = 9000.f;
	constexpr int32 LandedStashSlots = SkyburnProtocolConstants::ShipHoldCapacity;
}

class SKYBURNPROTOCOL_API FSkyburnProtocolShipStats
{
public:
	static FSkyburnProtocolShipRuntimeStats Build(const FSkyburnProtocolShipRow& Row, const FSkyburnProtocolShipResearchRanks& Research, bool bWarmRestart);
	static float ComputeStartupSeconds(const FSkyburnProtocolShipRow& Row, const FSkyburnProtocolShipResearchRanks& Research, bool bWarmRestart);
	static int32 ProgressionTierRank(ESkyburnProtocolProgressionTier Tier);
};
