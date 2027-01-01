// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/PlanetSkyRig.h"
#include "World/SkyburnProtocolWorldLayout.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Components/SkyAtmosphereComponent.h"
#include "EngineUtils.h"
#include "SkyburnProtocol.h"

APlanetSkyRig::APlanetSkyRig()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}

void APlanetSkyRig::BeginPlay()
{
	Super::BeginPlay();
	BuildForPlanet(Planet);
}

bool APlanetSkyRig::WorldHasActorOfClass(UClass* ActorClass) const
{
	UWorld* World = GetWorld();
	if (!World || !ActorClass)
	{
		return false;
	}

	for (TActorIterator<AActor> It(World, ActorClass); It; ++It)
	{
		if (*It && *It != this)
		{
			return true;
		}
	}
	return false;
}

void APlanetSkyRig::BuildForPlanet(ESkyburnProtocolPlanet InPlanet)
{
	Planet = InPlanet;
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;
	SpawnIfMissing(Planet);
}

void APlanetSkyRig::SpawnIfMissing(ESkyburnProtocolPlanet InPlanet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const SkyburnProtocolWorld::FPlanetWorldSpec Spec = SkyburnProtocolWorld::GetPlanetSpec(InPlanet);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	ADirectionalLight* Sun = nullptr;
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (*It)
		{
			Sun = *It;
			break;
		}
	}
	if (!Sun)
	{
		Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0.f, 0.f, 800.f), Spec.SunRotation, Params);
	}
	if (Sun)
	{
		Sun->SetActorRotation(Spec.SunRotation);
		if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			Dir->SetMobility(EComponentMobility::Movable);
			Dir->SetIntensity(FMath::Max(Spec.SunIntensity, 10.f));
			Dir->SetLightColor(Spec.SunColor);
			Dir->SetCastShadows(true);
			Dir->ContactShadowLength = 0.f;
			Dir->DynamicShadowDistanceMovableLight = 7000.f;
			Dir->ShadowAmount = 0.55f;
			Dir->SetAtmosphereSunLight(true);
			Dir->SetAtmosphereSunLightIndex(0);
			Dir->ForwardShadingPriority = 1;
			Dir->MarkRenderStateDirty();
			UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS sky sun pitch=%.1f atmosphere=%d"), Dir->GetComponentRotation().Pitch, Dir->IsUsedAsAtmosphereSunLight() ? 1 : 0);
		}
	}

	ASkyLight* Sky = nullptr;
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (*It)
		{
			Sky = *It;
			break;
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
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->SetIntensity(1.2f);
			SkyComp->bRealTimeCapture = true;
			SkyComp->SourceType = ESkyLightSourceType::SLS_CapturedScene;
			SkyComp->bLowerHemisphereIsBlack = false;
			SkyComp->MarkRenderStateDirty();
			SkyComp->RecaptureSky();
		}
	}

	ASkyAtmosphere* Atmosphere = nullptr;
	TArray<ASkyAtmosphere*> ExtraAtmospheres;
	for (TActorIterator<ASkyAtmosphere> It(World); It; ++It)
	{
		if (!*It)
		{
			continue;
		}
		if (!Atmosphere)
		{
			Atmosphere = *It;
		}
		else
		{
			ExtraAtmospheres.Add(*It);
		}
	}
	for (ASkyAtmosphere* Extra : ExtraAtmospheres)
	{
		Extra->Destroy();
	}
	if (!Atmosphere)
	{
		Atmosphere = World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	if (Atmosphere)
	{
		if (USkyAtmosphereComponent* Comp = Atmosphere->GetComponent())
		{
			Comp->SetRayleighScatteringScale(Spec.RayleighScale);
			Comp->SetMieScatteringScale(Spec.MieScale);
			Comp->SetAtmosphereHeight(60.f);
			Comp->SetSkyLuminanceFactor(FLinearColor(1.f, 1.f, 1.f));
			Comp->MarkRenderStateDirty();
		}
	}

	AVolumetricCloud* Clouds = nullptr;
	for (TActorIterator<AVolumetricCloud> It(World); It; ++It)
	{
		if (*It)
		{
			Clouds = *It;
			break;
		}
	}
	if (!Clouds)
	{
		Clouds = World->SpawnActor<AVolumetricCloud>(AVolumetricCloud::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	if (Clouds)
	{
		if (UVolumetricCloudComponent* Comp = Clouds->FindComponentByClass<UVolumetricCloudComponent>())
		{
			Comp->SetLayerBottomAltitude(2.4f);
			Comp->SetLayerHeight(6.5f);
			Comp->SetTracingStartMaxDistance(350.f);
			Comp->SetPlanetRadius(6360.f);
			Comp->MarkRenderStateDirty();
		}
	}

	AExponentialHeightFog* Fog = nullptr;
	TArray<AExponentialHeightFog*> ExtraFogs;
	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (!*It)
		{
			continue;
		}
		if (!Fog)
		{
			Fog = *It;
		}
		else
		{
			ExtraFogs.Add(*It);
		}
	}
	for (AExponentialHeightFog* Extra : ExtraFogs)
	{
		Extra->Destroy();
	}
	if (!Fog)
	{
		Fog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	if (Fog)
	{
		if (UExponentialHeightFogComponent* Comp = Fog->GetComponent())
		{
			Comp->SetFogDensity(Spec.FogDensity);
			Comp->SetFogInscatteringColor(Spec.FogColor);
			Comp->SetFogHeightFalloff(0.18f);
			Comp->SetVolumetricFog(true);
			Comp->MarkRenderStateDirty();
		}
	}
}

APlanetSkyRig* APlanetSkyRig::EnsureInWorld(UWorld* World, ESkyburnProtocolPlanet Planet)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<APlanetSkyRig> It(World); It; ++It)
	{
		if (APlanetSkyRig* Existing = *It)
		{
			Existing->bBuilt = false;
			Existing->BuildForPlanet(Planet);
			return Existing;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (APlanetSkyRig* Rig = World->SpawnActor<APlanetSkyRig>(APlanetSkyRig::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Rig->BuildForPlanet(Planet);
		return Rig;
	}
	return nullptr;
}
