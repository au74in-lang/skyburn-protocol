// Copyright Skyburn Protocol. All Rights Reserved.

#include "VFX/SkyburnProtocolLookLibrary.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Scalability.h"

namespace SkyburnProtocolLookPrivate
{
	static void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}

	static void SetCVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}

	static TAutoConsoleVariable<int32> CVarChromaticAberration(
		TEXT("dw.Look.ChromaticAberration"),
		1,
		TEXT("1 applies the subtle planet chromatic aberration. 0 disables it."),
		ECVF_Default);
}

FSkyburnProtocolPlanetLook USkyburnProtocolLookLibrary::GetPlanetLook(ESkyburnProtocolPlanet Planet)
{
	FSkyburnProtocolPlanetLook Look;
	Look.Planet = Planet;

	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead:
		Look.LutPath = TEXT("/Game/Art/LUTs/T_LUT_Homestead.T_LUT_Homestead");
		Look.BloomIntensity = 0.30f;
		Look.BloomThreshold = 1.2f;
		Look.AutoExposureBias = 0.08f;
		Look.AutoExposureMinBrightness = 0.42f;
		Look.AutoExposureMaxBrightness = 1.7f;
		Look.AutoExposureLowPercent = 74.f;
		Look.AutoExposureHighPercent = 90.f;
		Look.ColorSaturation = FVector4(0.94f, 1.04f, 0.90f, 1.f);
		Look.ColorContrast = FVector4(1.03f, 1.04f, 1.02f, 1.f);
		Look.ColorGamma = FVector4(1.f, 1.01f, 0.99f, 1.f);
		Look.ColorGain = FVector4(0.98f, 1.04f, 0.94f, 1.f);
		Look.WhiteTemp = 6400.f;
		Look.WhiteTint = -0.02f;
		Look.FilmSlope = 0.90f;
		Look.FilmToe = 0.50f;
		Look.FilmShoulder = 0.26f;
		Look.VignetteIntensity = 0.18f;
		Look.FilmGrainIntensity = 0.055f;
		Look.AmbientOcclusionIntensity = 0.50f;
		Look.AmbientOcclusionRadius = 130.f;
		Look.SceneFringeIntensity = 0.06f;
		Look.ColorGradingIntensity = 0.80f;
		break;

	case ESkyburnProtocolPlanet::Ashwake:
		Look.LutPath = TEXT("/Game/Art/LUTs/T_LUT_Ashwake.T_LUT_Ashwake");
		Look.BloomIntensity = 0.36f;
		Look.BloomThreshold = 1.05f;
		Look.AutoExposureBias = -0.18f;
		Look.AutoExposureMinBrightness = 0.22f;
		Look.AutoExposureMaxBrightness = 1.25f;
		Look.AutoExposureLowPercent = 70.f;
		Look.AutoExposureHighPercent = 86.f;
		Look.ColorSaturation = FVector4(0.82f, 0.80f, 0.74f, 1.f);
		Look.ColorContrast = FVector4(1.10f, 1.08f, 1.05f, 1.f);
		Look.ColorGamma = FVector4(1.02f, 0.99f, 0.96f, 1.f);
		Look.ColorGain = FVector4(1.06f, 0.94f, 0.84f, 1.f);
		Look.WhiteTemp = 5100.f;
		Look.WhiteTint = 0.05f;
		Look.FilmSlope = 0.84f;
		Look.FilmToe = 0.58f;
		Look.FilmShoulder = 0.30f;
		Look.FilmBlackClip = 0.01f;
		Look.VignetteIntensity = 0.32f;
		Look.FilmGrainIntensity = 0.11f;
		Look.AmbientOcclusionIntensity = 0.68f;
		Look.AmbientOcclusionRadius = 95.f;
		Look.SceneFringeIntensity = 0.10f;
		Look.ColorGradingIntensity = 0.92f;
		break;

	case ESkyburnProtocolPlanet::Haven:
	default:
		Look.LutPath = TEXT("/Game/Art/LUTs/T_LUT_Haven.T_LUT_Haven");
		Look.BloomIntensity = 0.28f;
		Look.BloomThreshold = 1.25f;
		Look.AutoExposureBias = 0.04f;
		Look.AutoExposureMinBrightness = 0.50f;
		Look.AutoExposureMaxBrightness = 1.45f;
		Look.AutoExposureLowPercent = 75.f;
		Look.AutoExposureHighPercent = 88.f;
		Look.ColorSaturation = FVector4(1.02f, 1.00f, 0.97f, 1.f);
		Look.ColorContrast = FVector4(1.02f, 1.02f, 1.01f, 1.f);
		Look.ColorGamma = FVector4(1.f, 1.f, 1.f, 1.f);
		Look.ColorGain = FVector4(1.03f, 1.01f, 0.98f, 1.f);
		Look.WhiteTemp = 6650.f;
		Look.WhiteTint = 0.f;
		Look.FilmSlope = 0.90f;
		Look.FilmToe = 0.48f;
		Look.FilmShoulder = 0.24f;
		Look.FilmWhiteClip = 0.06f;
		Look.VignetteIntensity = 0.20f;
		Look.FilmGrainIntensity = 0.045f;
		Look.AmbientOcclusionIntensity = 0.48f;
		Look.AmbientOcclusionRadius = 120.f;
		Look.SceneFringeIntensity = 0.07f;
		Look.ColorGradingIntensity = 0.78f;
		break;
	}

	return Look;
}

ESkyburnProtocolPlanet USkyburnProtocolLookLibrary::PlanetFromWorld(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return ESkyburnProtocolPlanet::Haven;
	}

	const UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return ESkyburnProtocolPlanet::Haven;
	}

	if (const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		return GS->GetCurrentPlanet();
	}

	const FString MapName = World->GetMapName();
	if (MapName.Contains(TEXT("Ashwake")))
	{
		return ESkyburnProtocolPlanet::Ashwake;
	}
	if (MapName.Contains(TEXT("Homestead")))
	{
		return ESkyburnProtocolPlanet::Homestead;
	}
	return ESkyburnProtocolPlanet::Haven;
}

void USkyburnProtocolLookLibrary::FillPostProcessSettings(FPostProcessSettings& Settings, const FSkyburnProtocolPlanetLook& Look, UTexture* Lut)
{
	Settings.bOverride_ToneCurveAmount = true;
	Settings.ToneCurveAmount = 1.f;
	Settings.bOverride_FilmSlope = true;
	Settings.FilmSlope = Look.FilmSlope;
	Settings.bOverride_FilmToe = true;
	Settings.FilmToe = Look.FilmToe;
	Settings.bOverride_FilmShoulder = true;
	Settings.FilmShoulder = Look.FilmShoulder;
	Settings.bOverride_FilmBlackClip = true;
	Settings.FilmBlackClip = Look.FilmBlackClip;
	Settings.bOverride_FilmWhiteClip = true;
	Settings.FilmWhiteClip = Look.FilmWhiteClip;
	Settings.bOverride_ExpandGamut = true;
	Settings.ExpandGamut = 0.7f;
	Settings.bOverride_BlueCorrection = true;
	Settings.BlueCorrection = 0.55f;

	Settings.bOverride_BloomIntensity = true;
	Settings.BloomIntensity = Look.BloomIntensity;
	Settings.bOverride_BloomThreshold = true;
	Settings.BloomThreshold = Look.BloomThreshold;
	Settings.bOverride_BloomMethod = true;
	Settings.BloomMethod = EBloomMethod::BM_SOG;

	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = Look.VignetteIntensity;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = Look.FilmGrainIntensity;

	Settings.bOverride_AmbientOcclusionIntensity = true;
	Settings.AmbientOcclusionIntensity = Look.AmbientOcclusionIntensity;
	Settings.bOverride_AmbientOcclusionRadius = true;
	Settings.AmbientOcclusionRadius = Look.AmbientOcclusionRadius;
	Settings.bOverride_AmbientOcclusionQuality = true;
	Settings.AmbientOcclusionQuality = 70.f;

	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = Look.AutoExposureBias;
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = Look.AutoExposureMinBrightness;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = Look.AutoExposureMaxBrightness;
	Settings.bOverride_AutoExposureLowPercent = true;
	Settings.AutoExposureLowPercent = Look.AutoExposureLowPercent;
	Settings.bOverride_AutoExposureHighPercent = true;
	Settings.AutoExposureHighPercent = Look.AutoExposureHighPercent;
	Settings.bOverride_AutoExposureSpeedUp = true;
	Settings.AutoExposureSpeedUp = 3.f;
	Settings.bOverride_AutoExposureSpeedDown = true;
	Settings.AutoExposureSpeedDown = 1.4f;

	Settings.bOverride_ColorSaturation = true;
	Settings.ColorSaturation = Look.ColorSaturation;
	Settings.bOverride_ColorContrast = true;
	Settings.ColorContrast = Look.ColorContrast;
	Settings.bOverride_ColorGamma = true;
	Settings.ColorGamma = Look.ColorGamma;
	Settings.bOverride_ColorGain = true;
	Settings.ColorGain = Look.ColorGain;
	Settings.bOverride_WhiteTemp = true;
	Settings.WhiteTemp = Look.WhiteTemp;
	Settings.bOverride_WhiteTint = true;
	Settings.WhiteTint = Look.WhiteTint;

	const bool bAberration = SkyburnProtocolLookPrivate::CVarChromaticAberration.GetValueOnGameThread() != 0;
	Settings.bOverride_SceneFringeIntensity = true;
	Settings.SceneFringeIntensity = bAberration ? Look.SceneFringeIntensity : 0.f;

	Settings.bOverride_MotionBlurAmount = true;
	Settings.MotionBlurAmount = 0.f;

	if (Lut)
	{
		Settings.bOverride_ColorGradingLUT = true;
		Settings.ColorGradingLUT = Lut;
		Settings.bOverride_ColorGradingIntensity = true;
		Settings.ColorGradingIntensity = Look.ColorGradingIntensity;
	}
}

APostProcessVolume* USkyburnProtocolLookLibrary::ApplyPlanetLook(UObject* WorldContext, ESkyburnProtocolPlanet Planet)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	APostProcessVolume* Volume = nullptr;
	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(World, APostProcessVolume::StaticClass(), Existing);
	for (AActor* Actor : Existing)
	{
		if (Actor && Actor->ActorHasTag(TEXT("SkyburnProtocolArtLook")))
		{
			Volume = Cast<APostProcessVolume>(Actor);
			break;
		}
	}

	if (!Volume)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Volume = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (!Volume)
		{
			return nullptr;
		}
		Volume->Tags.Add(TEXT("SkyburnProtocolArtLook"));
	}

	Volume->bUnbound = true;
	Volume->BlendWeight = 1.f;
	Volume->Priority = 10.f;

	const FSkyburnProtocolPlanetLook Look = GetPlanetLook(Planet);
	UTexture* Lut = nullptr;
	if (!Look.LutPath.IsEmpty())
	{
		Lut = LoadObject<UTexture>(nullptr, *Look.LutPath);
	}

	FillPostProcessSettings(Volume->Settings, Look, Lut);
	return Volume;
}

ESkyburnProtocolQualityPreset USkyburnProtocolLookLibrary::DetectQualityPreset()
{
	const Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	const int32 Combined = FMath::Min3(Levels.GlobalIlluminationQuality, Levels.ShadowQuality, Levels.ViewDistanceQuality);
	switch (FMath::Clamp(Combined, 0, 3))
	{
	case 0: return ESkyburnProtocolQualityPreset::Low;
	case 1: return ESkyburnProtocolQualityPreset::Medium;
	case 2: return ESkyburnProtocolQualityPreset::High;
	default: return ESkyburnProtocolQualityPreset::Epic;
	}
}

FString USkyburnProtocolLookLibrary::QualityPresetName(ESkyburnProtocolQualityPreset Preset)
{
	switch (Preset)
	{
	case ESkyburnProtocolQualityPreset::Low: return TEXT("Low");
	case ESkyburnProtocolQualityPreset::Medium: return TEXT("Medium");
	case ESkyburnProtocolQualityPreset::High: return TEXT("High");
	default: return TEXT("Epic");
	}
}

void USkyburnProtocolLookLibrary::ApplyQualityPreset(ESkyburnProtocolQualityPreset Preset)
{
	const int32 Level = static_cast<int32>(Preset);
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.SetFromSingleQualityLevel(Level);
	Scalability::SetQualityLevels(Levels);

	SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.ContactShadows"), Level >= 1 ? 1 : 0);
	// Shadow resolution stays high on every preset; lighter shadows come from sky and fill light, not lower resolution.
	SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), -0.5f);
	SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), -0.5f);
	SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.SSR.Quality"), Level <= 0 ? 1 : (Level == 1 ? 2 : 3));
	SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.SceneColorFringeQuality"), Level >= 2 ? 1 : 0);

	switch (Preset)
	{
	case ESkyburnProtocolQualityPreset::Low:
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 0);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.HardwareRayTracing"), 0);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.DiffuseIndirect.Allow"), 0);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.Allow"), 0);
		SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Nanite.MaxPixelsPerEdge"), 2.5f);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 1536);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("fx.Niagara.QualityLevel"), 0);
		break;
	case ESkyburnProtocolQualityPreset::Medium:
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 0);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.HardwareRayTracing"), 0);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.DiffuseIndirect.Allow"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.Allow"), 0);
		SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Nanite.MaxPixelsPerEdge"), 1.6f);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 1536);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("fx.Niagara.QualityLevel"), 1);
		break;
	case ESkyburnProtocolQualityPreset::High:
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.HardwareRayTracing"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.DiffuseIndirect.Allow"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.Allow"), 1);
		SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Nanite.MaxPixelsPerEdge"), 1.0f);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 1536);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("fx.Niagara.QualityLevel"), 2);
		break;
	case ESkyburnProtocolQualityPreset::Epic:
	default:
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.HardwareRayTracing"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.DiffuseIndirect.Allow"), 1);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Lumen.Reflections.Allow"), 1);
		SkyburnProtocolLookPrivate::SetCVarFloat(TEXT("r.Nanite.MaxPixelsPerEdge"), 1.0f);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 1536);
		SkyburnProtocolLookPrivate::SetCVarInt(TEXT("fx.Niagara.QualityLevel"), 3);
		break;
	}
}
