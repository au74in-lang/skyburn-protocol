// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/GreyboxBootstrap.h"
#include "World/AtmosphereBoundaryVolume.h"
#include "World/SkyburnProtocolWorldLayout.h"
#include "World/PlanetSkyRig.h"
#include "World/WorldLayoutActor.h"
#include "Loot/HavenCasinoActor.h"
#include "Loot/HomesteadPlot.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/AudioVolume.h"
#include "World/DestructibleProp.h"

AGreyboxBootstrap::AGreyboxBootstrap()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = false;
}

void AGreyboxBootstrap::BuildForPlanet(ESkyburnProtocolPlanet Planet)
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	SpawnLighting(Planet);
	SpawnPostProcess(Planet);
	SpawnAudioAndDestruction(Planet);

	APlanetSkyRig::EnsureInWorld(GetWorld(), Planet);
	AWorldLayoutActor::EnsureInWorld(GetWorld(), Planet);

	if (!AWorldLayoutActor::WorldHasAuthoredLandscape(GetWorld()))
	{
		TArray<AActor*> Starts;
		UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), Starts);
		if (Starts.Num() == 0)
		{
			switch (Planet)
			{
			case ESkyburnProtocolPlanet::Homestead: SpawnHomestead(); break;
			case ESkyburnProtocolPlanet::Ashwake: SpawnAshwake(); break;
			case ESkyburnProtocolPlanet::Haven:
			default: SpawnHaven(); break;
			}
		}
	}

	EnsureWalkableStart(Planet);
}

void AGreyboxBootstrap::SpawnLighting(ESkyburnProtocolPlanet Planet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	FRotator SunRot(-42.f, 35.f, 0.f);
	float SunIntensity = 8.f;
	FLinearColor SunColor(1.f, 0.93f, 0.82f);
	if (Planet == ESkyburnProtocolPlanet::Homestead)
	{
		SunRot = FRotator(-48.f, 20.f, 0.f);
		SunIntensity = 7.2f;
		SunColor = FLinearColor(1.f, 0.95f, 0.86f);
	}
	else if (Planet == ESkyburnProtocolPlanet::Ashwake)
	{
		SunRot = FRotator(-28.f, 55.f, 0.f);
		SunIntensity = 6.4f;
		SunColor = FLinearColor(1.f, 0.82f, 0.68f);
	}

	TArray<AActor*> ExistingSuns;
	UGameplayStatics::GetAllActorsOfClass(World, ADirectionalLight::StaticClass(), ExistingSuns);
	ADirectionalLight* Sun = ExistingSuns.Num() > 0 ? Cast<ADirectionalLight>(ExistingSuns[0]) : nullptr;
	for (int32 Index = 1; Index < ExistingSuns.Num(); ++Index)
	{
		if (ExistingSuns[Index])
		{
			ExistingSuns[Index]->Destroy();
		}
	}
	if (!Sun)
	{
		Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0.f, 0.f, 800.f), SunRot, Params);
	}
	if (Sun)
	{
		Sun->SetActorRotation(SunRot);
		if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			Dir->SetIntensity(SunIntensity);
			Dir->SetLightColor(SunColor);
			Dir->SetCastShadows(true);
			Dir->ContactShadowLength = 0.06f;
			Dir->SetAtmosphereSunLight(true);
			Dir->SetAtmosphereSunLightIndex(0);
			Dir->SetMobility(EComponentMobility::Movable);
			Dir->ForwardShadingPriority = 1;
			Dir->MarkRenderStateDirty();
		}
	}

	TArray<AActor*> ExistingSkies;
	UGameplayStatics::GetAllActorsOfClass(World, ASkyLight::StaticClass(), ExistingSkies);
	ASkyLight* Sky = ExistingSkies.Num() > 0 ? Cast<ASkyLight>(ExistingSkies[0]) : nullptr;
	for (int32 Index = 1; Index < ExistingSkies.Num(); ++Index)
	{
		if (ExistingSkies[Index])
		{
			ExistingSkies[Index]->Destroy();
		}
	}
	if (!Sky)
	{
		Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector(0.f, 0.f, 600.f), FRotator::ZeroRotator, Params);
	}
	if (Sky)
	{
		if (USkyLightComponent* SkyComp = Sky->GetLightComponent())
		{
			SkyComp->SetIntensity(1.f);
			SkyComp->bRealTimeCapture = true;
			SkyComp->MarkRenderStateDirty();
		}
	}

	TArray<AActor*> Atmospheres;
	UGameplayStatics::GetAllActorsOfClass(World, ASkyAtmosphere::StaticClass(), Atmospheres);
	if (Atmospheres.Num() == 0)
	{
		World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	TArray<AActor*> Fogs;
	UGameplayStatics::GetAllActorsOfClass(World, AExponentialHeightFog::StaticClass(), Fogs);
	if (Fogs.Num() == 0)
	{
		World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}

void AGreyboxBootstrap::SpawnPostProcess(ESkyburnProtocolPlanet Planet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TArray<AActor*> ExistingPP;
	UGameplayStatics::GetAllActorsOfClass(World, APostProcessVolume::StaticClass(), ExistingPP);
	if (ExistingPP.Num() > 0)
	{
		for (AActor* Actor : ExistingPP)
		{
			ApplyExposureBounds(Cast<APostProcessVolume>(Actor), Planet);
		}
		return;
	}

	APostProcessVolume* Volume = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!Volume)
	{
		return;
	}

	Volume->bUnbound = true;
	Volume->BlendWeight = 1.f;
	Volume->Priority = 1.f;

	FPostProcessSettings& S = Volume->Settings;
	S.bOverride_ToneCurveAmount = true;
	S.ToneCurveAmount = 1.f;
	S.bOverride_FilmSlope = true;
	S.FilmSlope = 0.88f;
	S.bOverride_FilmToe = true;
	S.FilmToe = 0.55f;
	S.bOverride_FilmShoulder = true;
	S.FilmShoulder = 0.26f;
	S.bOverride_FilmBlackClip = true;
	S.FilmBlackClip = 0.f;
	S.bOverride_FilmWhiteClip = true;
	S.FilmWhiteClip = 0.04f;
	S.bOverride_ExpandGamut = true;
	S.ExpandGamut = 1.f;
	S.bOverride_BlueCorrection = true;
	S.BlueCorrection = 0.6f;

	S.bOverride_BloomIntensity = true;
	S.bOverride_BloomThreshold = true;
	S.BloomThreshold = 1.f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.28f;
	S.bOverride_FilmGrainIntensity = true;
	S.FilmGrainIntensity = 0.08f;
	S.bOverride_AmbientOcclusionIntensity = true;
	S.AmbientOcclusionIntensity = 0.55f;
	S.bOverride_AmbientOcclusionRadius = true;
	S.AmbientOcclusionRadius = 120.f;
	S.bOverride_AmbientOcclusionQuality = true;
	S.AmbientOcclusionQuality = 80.f;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	S.bOverride_AutoExposureBias = true;
	S.bOverride_AutoExposureMinBrightness = true;
	S.bOverride_AutoExposureMaxBrightness = true;
	S.bOverride_ColorSaturation = true;
	S.bOverride_ColorContrast = true;
	S.bOverride_ColorGamma = true;
	S.bOverride_ColorGain = true;
	S.bOverride_WhiteTemp = true;
	S.bOverride_WhiteTint = true;
	S.bOverride_SceneFringeIntensity = true;
	S.SceneFringeIntensity = 0.12f;

	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead:
		S.BloomIntensity = 0.35f;
		S.AutoExposureBias = 0.15f;
		S.AutoExposureMinBrightness = -2.f;
		S.AutoExposureMaxBrightness = 14.f;
		S.ColorSaturation = FVector4(0.96f, 0.98f, 0.92f, 1.f);
		S.ColorContrast = FVector4(1.04f, 1.04f, 1.02f, 1.f);
		S.ColorGamma = FVector4(1.f, 1.f, 1.f, 1.f);
		S.ColorGain = FVector4(1.02f, 1.03f, 0.96f, 1.f);
		S.WhiteTemp = 6400.f;
		S.WhiteTint = 0.f;
		S.FilmGrainIntensity = 0.07f;
		break;
	case ESkyburnProtocolPlanet::Ashwake:
		S.BloomIntensity = 0.42f;
		S.AutoExposureBias = -0.15f;
		S.AutoExposureMinBrightness = -3.f;
		S.AutoExposureMaxBrightness = 12.f;
		S.ColorSaturation = FVector4(0.88f, 0.86f, 0.82f, 1.f);
		S.ColorContrast = FVector4(1.08f, 1.07f, 1.05f, 1.f);
		S.ColorGamma = FVector4(1.f, 0.99f, 0.97f, 1.f);
		S.ColorGain = FVector4(1.05f, 0.96f, 0.88f, 1.f);
		S.WhiteTemp = 5200.f;
		S.WhiteTint = 0.04f;
		S.FilmGrainIntensity = 0.12f;
		S.VignetteIntensity = 0.34f;
		S.AmbientOcclusionIntensity = 0.65f;
		break;
	case ESkyburnProtocolPlanet::Haven:
	default:
		S.BloomIntensity = 0.38f;
		S.AutoExposureBias = 0.25f;
		S.AutoExposureMinBrightness = -2.f;
		S.AutoExposureMaxBrightness = 14.f;
		S.ColorSaturation = FVector4(1.f, 0.99f, 0.97f, 1.f);
		S.ColorContrast = FVector4(1.03f, 1.03f, 1.02f, 1.f);
		S.ColorGamma = FVector4(1.f, 1.f, 1.f, 1.f);
		S.ColorGain = FVector4(1.02f, 1.f, 0.98f, 1.f);
		S.WhiteTemp = 6700.f;
		S.WhiteTint = 0.f;
		S.FilmGrainIntensity = 0.06f;
		break;
	}

	ApplyExposureBounds(Volume, Planet);
}

void AGreyboxBootstrap::ApplyExposureBounds(APostProcessVolume* Volume, ESkyburnProtocolPlanet Planet)
{
	if (!Volume)
	{
		return;
	}

	Volume->bUnbound = true;
	Volume->BlendWeight = 1.f;
	FPostProcessSettings& S = Volume->Settings;
	S.bOverride_AutoExposureMethod = true;
	S.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	S.bOverride_AutoExposureMinBrightness = true;
	S.bOverride_AutoExposureMaxBrightness = true;
	S.bOverride_AutoExposureBias = true;
	if (Planet == ESkyburnProtocolPlanet::Ashwake)
	{
		S.AutoExposureMinBrightness = -3.f;
		S.AutoExposureMaxBrightness = 12.f;
		S.AutoExposureBias = -0.1f;
	}
	else
	{
		S.AutoExposureMinBrightness = -2.f;
		S.AutoExposureMaxBrightness = 14.f;
		S.AutoExposureBias = 0.15f;
	}
}

void AGreyboxBootstrap::EnsureWalkableStart(ESkyburnProtocolPlanet Planet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> EmptyLandscapes;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || !Actor->GetClass()->GetName().Contains(TEXT("Landscape")))
		{
			continue;
		}
		TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
		bool bHasCollision = false;
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (Primitive && Primitive->IsCollisionEnabled())
			{
				bHasCollision = true;
				break;
			}
		}
		if (!bHasCollision)
		{
			EmptyLandscapes.Add(Actor);
		}
	}
	for (AActor* Actor : EmptyLandscapes)
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}

	const SkyburnProtocolWorld::FPlanetWorldSpec Spec = SkyburnProtocolWorld::GetPlanetSpec(Planet);
	const FVector SafeStart(Spec.PlayerStart.X, Spec.PlayerStart.Y, FMath::Max(Spec.PlayerStart.Z, 220.f));

	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(World, APlayerStart::StaticClass(), Starts);
	APlayerStart* Start = Starts.Num() > 0 ? Cast<APlayerStart>(Starts[0]) : nullptr;
	for (int32 Index = 1; Index < Starts.Num(); ++Index)
	{
		if (Starts[Index])
		{
			Starts[Index]->Destroy();
		}
	}
	if (!Start)
	{
		Start = World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), SafeStart, FRotator::ZeroRotator);
	}
	if (Start)
	{
		FVector Loc = Start->GetActorLocation();
		if (Loc.Z < 180.f || Loc.SizeSquared2D() < 50.f)
		{
			Loc = SafeStart;
		}
		else
		{
			Loc.Z = FMath::Max(Loc.Z, SafeStart.Z);
		}
		Start->SetActorLocation(Loc);
	}

	const FVector TraceStart = (Start ? Start->GetActorLocation() : SafeStart) + FVector(0.f, 0.f, 80.f);
	const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, 4000.f);
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SkyburnProtocolStartGround), false, Start);
	const bool bHitGround = World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams);
	if (!bHitGround)
	{
		const float FloorScale = Planet == ESkyburnProtocolPlanet::Ashwake ? 120.f : 90.f;
		SpawnFloor(FLinearColor(0.42f, 0.4f, 0.36f), FloorScale);
		if (Planet == ESkyburnProtocolPlanet::Haven)
		{
			SpawnCoverBlock(FVector(-1500.f, -3600.f, 220.f), FVector(2.f, 16.f, 5.f));
			SpawnCoverBlock(FVector(1500.f, -3600.f, 220.f), FVector(2.f, 16.f, 5.f));
			SpawnCoverBlock(FVector(0.f, -4400.f, 220.f), FVector(32.f, 1.2f, 5.f));
		}
	}
}

AActor* AGreyboxBootstrap::SpawnMeshActor(const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (!Actor)
	{
		return nullptr;
	}

	if (UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent())
	{
		Mesh->SetMobility(EComponentMobility::Static);
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			Mesh->SetStaticMesh(Cube);
		}
		Mesh->SetWorldScale3D(Scale);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")))
		{
			Mesh->SetMaterial(0, Master);
		}
		if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
			MID->SetScalarParameterValue(TEXT("Roughness"), 0.72f);
			MID->SetScalarParameterValue(TEXT("Metallic"), 0.04f);
		}
	}
	return Actor;
}

void AGreyboxBootstrap::SpawnAudioAndDestruction(ESkyburnProtocolPlanet Planet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AAudioVolume* Interior = World->SpawnActor<AAudioVolume>(AAudioVolume::StaticClass(), FVector(0.f, 800.f, 150.f), FRotator::ZeroRotator, Params))
	{
		Interior->SetActorScale3D(FVector(18.f, 10.f, 6.f));
		FReverbSettings Reverb = Interior->GetReverbSettings();
		Reverb.bApplyReverb = true;
		Reverb.Volume = 0.6f;
		Reverb.FadeTime = 0.5f;
		Interior->SetReverbSettings(Reverb);

		FInteriorSettings Occlusion = Interior->GetInteriorSettings();
		Occlusion.bIsWorldSettings = false;
		Occlusion.ExteriorVolume = 0.45f;
		Occlusion.ExteriorTime = 0.5f;
		Occlusion.ExteriorLPF = 1200.f;
		Occlusion.InteriorVolume = 1.f;
		Interior->SetInteriorSettings(Occlusion);
	}

	const int32 PropCount = (Planet == ESkyburnProtocolPlanet::Ashwake) ? 4 : 2;
	for (int32 i = 0; i < PropCount; ++i)
	{
		const FVector Loc(350.f + i * 160.f, -250.f, 50.f);
		if (ADestructibleProp* Prop = World->SpawnActor<ADestructibleProp>(ADestructibleProp::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			Prop->Kind = (i % 3 == 0) ? ESkyburnProtocolDestructibleKind::Glass : ((i % 3 == 1) ? ESkyburnProtocolDestructibleKind::Crate : ESkyburnProtocolDestructibleKind::Cover);
			Prop->MaxHealth = (Prop->Kind == ESkyburnProtocolDestructibleKind::Glass) ? 12.f : 40.f;
		}
	}
}

void AGreyboxBootstrap::SpawnFloor(const FLinearColor& Color, float ScaleXY)
{
	SpawnMeshActor(FVector(0.f, 0.f, -50.f), FVector(ScaleXY, ScaleXY, 1.f), Color);
}

void AGreyboxBootstrap::SpawnCoverBlock(const FVector& Location, const FVector& Scale)
{
	SpawnMeshActor(Location, Scale, FLinearColor(0.28f, 0.27f, 0.25f));
}

void AGreyboxBootstrap::SpawnDistrictMarker(const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	SpawnMeshActor(Location, Scale, Color);
}

void AGreyboxBootstrap::SpawnHaven()
{
	SpawnFloor(FLinearColor(0.42f, 0.4f, 0.36f), 80.f);
	// Casino district blockout. Final layout follows Docs/MapLayouts and Docs/Planets/Haven.md.
	SpawnCoverBlock(FVector(0.f, 800.f, 150.f), FVector(18.f, 10.f, 4.f));
	SpawnDistrictMarker(FVector(-400.f, 800.f, 220.f), FVector(2.f, 10.f, 5.f), FLinearColor(0.45f, 0.32f, 0.22f));
	SpawnDistrictMarker(FVector(1000.f, 800.f, 220.f), FVector(2.f, 10.f, 5.f), FLinearColor(0.45f, 0.32f, 0.22f));
	SpawnDistrictMarker(FVector(300.f, 1200.f, 80.f), FVector(16.f, 2.f, 2.f), FLinearColor(0.38f, 0.28f, 0.2f));
	SpawnCoverBlock(FVector(-900.f, -200.f, 120.f), FVector(8.f, 8.f, 3.f));

	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto SpawnTable = [&](ESkyburnProtocolCasinoGame Game, const FVector& Loc)
	{
		if (AHavenCasinoActor* Table = World->SpawnActor<AHavenCasinoActor>(AHavenCasinoActor::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			Table->Game = Game;
		}
	};

	SpawnTable(ESkyburnProtocolCasinoGame::Roulette, FVector(200.f, 700.f, 40.f));
	SpawnTable(ESkyburnProtocolCasinoGame::Slots, FVector(400.f, 700.f, 40.f));
	SpawnTable(ESkyburnProtocolCasinoGame::Blackjack, FVector(600.f, 700.f, 40.f));
	SpawnTable(ESkyburnProtocolCasinoGame::Dice, FVector(800.f, 700.f, 40.f));
}

void AGreyboxBootstrap::SpawnHomestead()
{
	SpawnFloor(FLinearColor(0.33f, 0.38f, 0.28f), 90.f);
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	struct FPlotSpawn
	{
		const TCHAR* Id;
		int32 Price;
		FVector Location;
	};
	const FPlotSpawn Plots[] = {
		{ TEXT("plot-local-1"), 90, FVector(-1000.f, 400.f, 20.f) },
		{ TEXT("plot-shore"), 75, FVector(3400.f, 3800.f, 20.f) },
		{ TEXT("plot-ridge"), 125, FVector(-4800.f, -3400.f, 20.f) },
		{ TEXT("plot-cross"), 110, FVector(2200.f, -3200.f, 20.f) },
		{ TEXT("plot-cove"), 80, FVector(-4000.f, 4400.f, 20.f) },
	};
	for (const FPlotSpawn& Spawn : Plots)
	{
		if (AHomesteadPlot* Plot = World->SpawnActor<AHomesteadPlot>(AHomesteadPlot::StaticClass(), Spawn.Location, FRotator::ZeroRotator, Params))
		{
			Plot->SetPlotId(Spawn.Id);
			Plot->ClaimCost = Spawn.Price;
		}
	}
}

void AGreyboxBootstrap::SpawnAshwake()
{
	SpawnFloor(FLinearColor(0.3f, 0.24f, 0.2f), 100.f);
	// Greybox stand-ins until the World Partition landscape, river, PCG foliage, docks, and alleys exist.
	SpawnDistrictMarker(FVector(0.f, 1800.f, -20.f), FVector(80.f, 8.f, 0.15f), FLinearColor(0.12f, 0.22f, 0.28f));
	SpawnDistrictMarker(FVector(-1600.f, 400.f, 40.f), FVector(10.f, 18.f, 1.2f), FLinearColor(0.22f, 0.2f, 0.18f));
	SpawnDistrictMarker(FVector(-1600.f, 900.f, 80.f), FVector(3.f, 3.f, 4.f), FLinearColor(0.25f, 0.23f, 0.2f));
	SpawnCoverBlock(FVector(500.f, 0.f, 80.f), FVector(3.f, 8.f, 2.f));
	SpawnCoverBlock(FVector(900.f, 300.f, 80.f), FVector(4.f, 2.f, 2.f));
	SpawnCoverBlock(FVector(900.f, -300.f, 180.f), FVector(6.f, 6.f, 0.4f));
	SpawnCoverBlock(FVector(1200.f, 0.f, 80.f), FVector(2.f, 10.f, 3.f));
	SpawnCoverBlock(FVector(200.f, -500.f, 140.f), FVector(5.f, 5.f, 3.5f));
	SpawnDistrictMarker(FVector(700.f, -900.f, 160.f), FVector(1.2f, 8.f, 4.f), FLinearColor(0.18f, 0.16f, 0.15f));
	SpawnDistrictMarker(FVector(980.f, -900.f, 160.f), FVector(1.2f, 8.f, 4.f), FLinearColor(0.18f, 0.16f, 0.15f));
	SpawnDistrictMarker(FVector(-800.f, -200.f, 220.f), FVector(12.f, 10.f, 5.f), FLinearColor(0.26f, 0.22f, 0.18f));
}
