// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SkyburnProtocolTypes.h"

/**
 * Canonical planet layout in Unreal centimeters.
 * Design-blueprint zone numbers are web-prototype meters; World converts them
 * and then scales each planet so the playable bowl matches the landscape.
 * Other teams should query these helpers or the spawned World actors.
 */
namespace SkyburnProtocolWorld
{
	constexpr int32 HeightmapResolution = 505;

	/** Web prototype meters to Unreal centimeters. */
	constexpr float MetersToCm = 100.f;

	constexpr float DesignZoneRadiusCm = SkyburnProtocolConstants::ZoneRadius * MetersToCm;
	constexpr float DesignAtmosphereCeilingCm = SkyburnProtocolConstants::AtmosphereCeiling * MetersToCm;
	constexpr float DesignLeaveMarginCm = SkyburnProtocolConstants::LeaveMargin * MetersToCm;

	struct FPlanetWorldSpec
	{
		ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;
		float LandscapeHalfExtentCm = 25200.f;
		float AtmosphereRadiusCm = 13200.f;
		float AtmosphereCeilingCm = 7800.f;
		float LeaveMarginCm = 3600.f;
		float PlayerStartZCm = 220.f;
		FVector PlayerStart = FVector(0.f, -1800.f, 220.f);
		FLinearColor GroundColor = FLinearColor(0.42f, 0.40f, 0.36f);
		FLinearColor SunColor = FLinearColor(1.f, 0.93f, 0.82f);
		FRotator SunRotation = FRotator(-42.f, 35.f, 0.f);
		float SunIntensity = 8.f;
		float FogDensity = 0.018f;
		FLinearColor FogColor = FLinearColor(0.62f, 0.70f, 0.78f);
		float CloudCoverage = 0.45f;
		float RayleighScale = 0.0331f;
		float MieScale = 0.003996f;
	};

	struct FHomesteadPlotLayout
	{
		const TCHAR* PlotId;
		const TCHAR* DisplayName;
		const TCHAR* SizeName;
		int32 Price;
		float HexRadiusCm;
		FVector Location;
		float PadHeightCm;
	};

	inline FPlanetWorldSpec GetPlanetSpec(ESkyburnProtocolPlanet Planet)
	{
		FPlanetWorldSpec Spec;
		Spec.Planet = Planet;

		switch (Planet)
		{
		case ESkyburnProtocolPlanet::Homestead:
			Spec.LandscapeHalfExtentCm = 50400.f;
			Spec.AtmosphereRadiusCm = 42000.f;
			Spec.AtmosphereCeilingCm = 24800.f;
			Spec.LeaveMarginCm = 11400.f;
			Spec.PlayerStart = FVector(0.f, -6200.f, 240.f);
			Spec.PlayerStartZCm = 240.f;
			Spec.GroundColor = FLinearColor(0.28f, 0.38f, 0.22f);
			Spec.SunColor = FLinearColor(1.f, 0.95f, 0.86f);
			Spec.SunRotation = FRotator(-48.f, 20.f, 0.f);
			Spec.SunIntensity = 7.2f;
			Spec.FogDensity = 0.012f;
			Spec.FogColor = FLinearColor(0.70f, 0.78f, 0.72f);
			Spec.CloudCoverage = 0.38f;
			Spec.RayleighScale = 0.0331f;
			Spec.MieScale = 0.0032f;
			break;
		case ESkyburnProtocolPlanet::Ashwake:
			Spec.LandscapeHalfExtentCm = 100800.f;
			Spec.AtmosphereRadiusCm = 86000.f;
			Spec.AtmosphereCeilingCm = 50800.f;
			Spec.LeaveMarginCm = 23400.f;
			Spec.PlayerStart = FVector(0.f, 4200.f, 260.f);
			Spec.PlayerStartZCm = 260.f;
			Spec.GroundColor = FLinearColor(0.30f, 0.24f, 0.20f);
			Spec.SunColor = FLinearColor(1.f, 0.82f, 0.68f);
			Spec.SunRotation = FRotator(-28.f, 55.f, 0.f);
			Spec.SunIntensity = 6.4f;
			Spec.FogDensity = 0.028f;
			Spec.FogColor = FLinearColor(0.55f, 0.42f, 0.32f);
			Spec.CloudCoverage = 0.52f;
			Spec.RayleighScale = 0.028f;
			Spec.MieScale = 0.0065f;
			break;
		case ESkyburnProtocolPlanet::Haven:
		default:
			Spec.LandscapeHalfExtentCm = 25200.f;
			Spec.AtmosphereRadiusCm = 21000.f;
			Spec.AtmosphereCeilingCm = 12400.f;
			Spec.LeaveMarginCm = 5700.f;
			Spec.PlayerStart = FVector(0.f, -2200.f, 220.f);
			Spec.PlayerStartZCm = 220.f;
			Spec.GroundColor = FLinearColor(0.42f, 0.40f, 0.36f);
			Spec.SunColor = FLinearColor(1.f, 0.93f, 0.82f);
			Spec.SunRotation = FRotator(-42.f, 35.f, 0.f);
			Spec.SunIntensity = 8.f;
			Spec.FogDensity = 0.016f;
			Spec.FogColor = FLinearColor(0.58f, 0.66f, 0.78f);
			Spec.CloudCoverage = 0.42f;
			Spec.RayleighScale = 0.0331f;
			Spec.MieScale = 0.003996f;
			break;
		}

		return Spec;
	}

	/** Five claimable plots. Prices and ids match Content/Data/DT_HomesteadPlots.csv. */
	inline void GetHomesteadPlots(TArray<FHomesteadPlotLayout>& OutPlots)
	{
		OutPlots.Reset();
		OutPlots.Add({ TEXT("plot-local-1"), TEXT("Amber Meadow"), TEXT("Medium"), 90, 1600.f, FVector(0.f, 0.f, 20.f), 18.f });
		OutPlots.Add({ TEXT("plot-shore"), TEXT("Glass Shore"), TEXT("Small"), 75, 1100.f, FVector(4200.f, 1800.f, 12.f), 10.f });
		OutPlots.Add({ TEXT("plot-ridge"), TEXT("Wind Ridge"), TEXT("Large"), 125, 2200.f, FVector(-4800.f, -2800.f, 420.f), 40.f });
		OutPlots.Add({ TEXT("plot-cross"), TEXT("Crosswind Flat"), TEXT("Medium"), 110, 1600.f, FVector(3600.f, -3200.f, 40.f), 22.f });
		OutPlots.Add({ TEXT("plot-cove"), TEXT("Quiet Cove"), TEXT("Small"), 80, 1100.f, FVector(-3800.f, 3600.f, 8.f), 8.f });
	}

	inline FVector HexCorner(const FVector& Center, float RadiusCm, int32 CornerIndex, float HeightCm)
	{
		const float Angle = FMath::DegreesToRadians(60.f * static_cast<float>(CornerIndex) - 30.f);
		return FVector(Center.X + FMath::Cos(Angle) * RadiusCm, Center.Y + FMath::Sin(Angle) * RadiusCm, HeightCm);
	}
}
