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
#include "EngineUtils.h"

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

	if (!WorldHasActorOfClass(ADirectionalLight::StaticClass()))
	{
		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0.f, 0.f, 800.f), Spec.SunRotation, Params))
		{
			if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				Dir->SetIntensity(Spec.SunIntensity);
				Dir->SetLightColor(Spec.SunColor);
				Dir->SetCastShadows(true);
				Dir->ContactShadowLength = 0.06f;
				Dir->SetAtmosphereSunLight(true);
				Dir->ForwardShadingPriority = 1;
				Dir->MarkRenderStateDirty();
			}
		}
	}

	if (!WorldHasActorOfClass(ASkyLight::StaticClass()))
	{
		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector(0.f, 0.f, 600.f), FRotator::ZeroRotator, Params))
		{
			if (USkyLightComponent* SkyComp = Sky->GetLightComponent())
			{
				SkyComp->SetIntensity(1.f);
				SkyComp->bRealTimeCapture = true;
			}
		}
	}

	if (!WorldHasActorOfClass(ASkyAtmosphere::StaticClass()))
	{
		if (ASkyAtmosphere* Atmosphere = World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			if (USkyAtmosphereComponent* Comp = Atmosphere->GetComponent())
			{
				Comp->SetRayleighScatteringScale(Spec.RayleighScale);
				Comp->SetMieScatteringScale(Spec.MieScale);
				Comp->SetAtmosphereHeight(60.f);
			}
		}
	}

	if (!WorldHasActorOfClass(AVolumetricCloud::StaticClass()))
	{
		if (AVolumetricCloud* Clouds = World->SpawnActor<AVolumetricCloud>(AVolumetricCloud::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			if (UVolumetricCloudComponent* Comp = Clouds->FindComponentByClass<UVolumetricCloudComponent>())
			{
				Comp->SetLayerBottomAltitude(2.4f);
				Comp->SetLayerHeight(6.5f);
				Comp->SetTracingStartMaxDistance(350.f);
				Comp->SetPlanetRadius(6360.f);
			}
		}
	}

	if (!WorldHasActorOfClass(AExponentialHeightFog::StaticClass()))
	{
		if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			if (UExponentialHeightFogComponent* Comp = Fog->GetComponent())
			{
				Comp->SetFogDensity(Spec.FogDensity);
				Comp->SetFogInscatteringColor(Spec.FogColor);
				Comp->SetFogHeightFalloff(0.18f);
				Comp->SetVolumetricFog(true);
			}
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
