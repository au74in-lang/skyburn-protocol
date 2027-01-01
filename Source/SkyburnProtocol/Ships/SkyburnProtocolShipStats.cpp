// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolShipStats.h"

int32 FSkyburnProtocolShipStats::ProgressionTierRank(ESkyburnProtocolProgressionTier Tier)
{
	switch (Tier)
	{
	case ESkyburnProtocolProgressionTier::Uncommon: return 2;
	case ESkyburnProtocolProgressionTier::Epic: return 3;
	case ESkyburnProtocolProgressionTier::Legendary: return 4;
	case ESkyburnProtocolProgressionTier::Common:
	default: return 1;
	}
}

float FSkyburnProtocolShipStats::ComputeStartupSeconds(const FSkyburnProtocolShipRow& Row, const FSkyburnProtocolShipResearchRanks& Research, bool bWarmRestart)
{
	float Startup = Row.EngineStartupSeconds;
	if (Row.ShipId != ESkyburnProtocolShipId::LoanSkiff)
	{
		const int32 CatalogTier = ProgressionTierRank(Row.Tier);
		const int32 ResearchTier = FMath::Max(CatalogTier, FMath::Max(1, Research.HighestRank()));
		Startup = FMath::Max(0.9f, Startup - static_cast<float>(ResearchTier - 1) * 0.55f);
		Startup -= static_cast<float>(FMath::Max(0, Research.Engines)) * 0.28f;
		Startup = FMath::Max(0.7f, Startup);
	}

	if (bWarmRestart)
	{
		Startup *= SkyburnProtocolShipTuning::WarmRestartScale;
	}

	return FMath::Max(0.25f, Startup);
}

FSkyburnProtocolShipRuntimeStats FSkyburnProtocolShipStats::Build(const FSkyburnProtocolShipRow& Row, const FSkyburnProtocolShipResearchRanks& Research, bool bWarmRestart)
{
	FSkyburnProtocolShipRuntimeStats Stats;
	Stats.ShipId = Row.ShipId;
	Stats.DisplayName = Row.DisplayName;
	Stats.Tier = Row.Tier;
	Stats.Hull = Row.Hull;
	Stats.Shield = Row.Shield;
	Stats.Acceleration = Row.Acceleration;
	Stats.MaxSpeed = Row.MaxSpeed;
	Stats.BoostAcceleration = Row.Acceleration * 2.05f;
	Stats.BoostSpeed = Row.BoostSpeed;
	Stats.CargoSlots = Row.CargoSlots;
	Stats.Handling = Row.Handling;
	Stats.bHasWeapons = Row.bHasWeapons;
	Stats.WeaponDamage = Row.WeaponDamage;
	Stats.Price = Row.Price;
	Stats.ShieldRegenPerSecond = 8.f;
	Stats.FireDelaySeconds = 0.18f;
	Stats.EngineStartupSeconds = ComputeStartupSeconds(Row, Research, bWarmRestart);

	if (Row.ShipId != ESkyburnProtocolShipId::LoanSkiff)
	{
		const int32 ShieldRank = FMath::Max(0, Research.Shields);
		const int32 EngineRank = FMath::Max(0, Research.Engines);
		const int32 WeaponRank = FMath::Max(0, Research.Weapons);
		const int32 CargoRank = FMath::Max(0, Research.Cargo);

		Stats.Shield += 22.f * static_cast<float>(ShieldRank);
		Stats.ShieldRegenPerSecond = 8.f + 2.5f * static_cast<float>(ShieldRank);
		Stats.Acceleration += 600.f * static_cast<float>(EngineRank);
		Stats.MaxSpeed += 700.f * static_cast<float>(EngineRank);
		Stats.BoostAcceleration += 800.f * static_cast<float>(EngineRank);
		Stats.BoostSpeed += 1200.f * static_cast<float>(EngineRank);
		Stats.WeaponDamage += 6.f * static_cast<float>(WeaponRank);
		Stats.CargoSlots += 2 * CargoRank;
		Stats.FireDelaySeconds = FMath::Max(0.09f, 0.18f - static_cast<float>(WeaponRank) * 0.018f);
	}

	return Stats;
}
