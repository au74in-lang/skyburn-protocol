// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeLookTypes.generated.h"

UENUM(BlueprintType)
enum class EDriftwakeQualityPreset : uint8
{
	Low		UMETA(DisplayName = "Low"),
	Medium	UMETA(DisplayName = "Medium"),
	High	UMETA(DisplayName = "High"),
	Epic	UMETA(DisplayName = "Epic")
};

/** Canonical planet grade. Greybox and maps can apply this without owning the look numbers. */
USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakePlanetLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	EDriftwakePlanet Planet = EDriftwakePlanet::Haven;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FString LutPath;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float BloomIntensity = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float BloomThreshold = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AutoExposureBias = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AutoExposureMinBrightness = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AutoExposureMaxBrightness = 1.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AutoExposureLowPercent = 72.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AutoExposureHighPercent = 88.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FVector4 ColorSaturation = FVector4(1.f, 1.f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FVector4 ColorContrast = FVector4(1.03f, 1.03f, 1.02f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FVector4 ColorGamma = FVector4(1.f, 1.f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FVector4 ColorGain = FVector4(1.02f, 1.f, 0.98f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float WhiteTemp = 6650.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float WhiteTint = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmSlope = 0.88f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmToe = 0.52f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmShoulder = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmBlackClip = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmWhiteClip = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float VignetteIntensity = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float FilmGrainIntensity = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AmbientOcclusionIntensity = 0.52f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float AmbientOcclusionRadius = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float SceneFringeIntensity = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	float ColorGradingIntensity = 0.85f;
};
