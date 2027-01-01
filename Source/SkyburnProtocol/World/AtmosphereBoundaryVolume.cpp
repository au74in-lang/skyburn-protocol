// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/AtmosphereBoundaryVolume.h"
#include "World/SkyburnProtocolWorldLayout.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AAtmosphereBoundaryVolume::AAtmosphereBoundaryVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	QuerySphere = CreateDefaultSubobject<USphereComponent>(TEXT("QuerySphere"));
	QuerySphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	QuerySphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	QuerySphere->SetGenerateOverlapEvents(false);
	SetRootComponent(QuerySphere);

	HazeShell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HazeShell"));
	HazeShell->SetupAttachment(QuerySphere);
	HazeShell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HazeShell->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		HazeShell->SetStaticMesh(SphereMesh.Object);
	}
}

void AAtmosphereBoundaryVolume::BeginPlay()
{
	Super::BeginPlay();
	ConfigureForPlanet(Planet);
}

void AAtmosphereBoundaryVolume::ConfigureForPlanet(ESkyburnProtocolPlanet InPlanet)
{
	Planet = InPlanet;
	const SkyburnProtocolWorld::FPlanetWorldSpec Spec = SkyburnProtocolWorld::GetPlanetSpec(Planet);
	AtmosphereRadiusCm = Spec.AtmosphereRadiusCm;
	AtmosphereCeilingCm = Spec.AtmosphereCeilingCm;
	LeaveMarginCm = Spec.LeaveMarginCm;
	ZoneOrigin = GetActorLocation();
	RefreshVisuals();
}

void AAtmosphereBoundaryVolume::RefreshVisuals()
{
	const float OuterRadius = AtmosphereRadiusCm + LeaveMarginCm;
	if (QuerySphere)
	{
		QuerySphere->SetSphereRadius(OuterRadius);
	}

	if (HazeShell)
	{
		// Engine sphere is 50 cm radius at scale 1.
		const float ScaleXY = (AtmosphereRadiusCm * 2.f) / 100.f;
		const float ScaleZ = (AtmosphereCeilingCm * 2.f) / 100.f;
		HazeShell->SetRelativeScale3D(FVector(ScaleXY, ScaleXY, ScaleZ));
		HazeShell->SetRelativeLocation(FVector(0.f, 0.f, AtmosphereCeilingCm * 0.15f));

		if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")))
		{
			HazeShell->SetMaterial(0, Master);
		}
		if (UMaterialInstanceDynamic* MID = HazeShell->CreateAndSetMaterialInstanceDynamic(0))
		{
			const FLinearColor Haze(0.55f, 0.68f, 0.82f, 0.08f);
			MID->SetVectorParameterValue(TEXT("Color"), Haze);
			MID->SetVectorParameterValue(TEXT("BaseColorTint"), Haze);
			MID->SetScalarParameterValue(TEXT("Roughness"), 1.f);
			MID->SetScalarParameterValue(TEXT("Metallic"), 0.f);
		}
		HazeShell->SetVisibility(true);
	}
}

float AAtmosphereBoundaryVolume::GetNormalizedRadius(FVector WorldLocation) const
{
	const FVector Local = WorldLocation - ZoneOrigin;
	const float Radius = FMath::Max(1.f, AtmosphereRadiusCm);
	const float Ceiling = FMath::Max(1.f, AtmosphereCeilingCm);
	const float Horiz = FVector(Local.X, Local.Y, 0.f).Size() / Radius;
	const float Vert = FMath::Max(0.f, Local.Z) / Ceiling;
	return FMath::Sqrt(Horiz * Horiz + Vert * Vert);
}

bool AAtmosphereBoundaryVolume::IsInsideAtmosphere(FVector WorldLocation) const
{
	return GetNormalizedRadius(WorldLocation) <= 1.f;
}

bool AAtmosphereBoundaryVolume::IsPastLeaveMargin(FVector WorldLocation) const
{
	const float Radius = FMath::Max(1.f, AtmosphereRadiusCm);
	const float Ceiling = FMath::Max(1.f, AtmosphereCeilingCm);
	const float MarginScale = 1.f + (LeaveMarginCm / FMath::Max(Radius, Ceiling));
	return GetNormalizedRadius(WorldLocation) >= MarginScale;
}

float AAtmosphereBoundaryVolume::GetLeaveAlpha(FVector WorldLocation) const
{
	const float Radius = FMath::Max(1.f, AtmosphereRadiusCm);
	const float Ceiling = FMath::Max(1.f, AtmosphereCeilingCm);
	const float MarginScale = 1.f + (LeaveMarginCm / FMath::Max(Radius, Ceiling));
	const float Norm = GetNormalizedRadius(WorldLocation);
	if (Norm <= 1.f)
	{
		return 0.f;
	}
	return FMath::Clamp((Norm - 1.f) / FMath::Max(0.001f, MarginScale - 1.f), 0.f, 1.f);
}

AAtmosphereBoundaryVolume* AAtmosphereBoundaryVolume::FindInWorld(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return nullptr;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AAtmosphereBoundaryVolume> It(World); It; ++It)
	{
		if (AAtmosphereBoundaryVolume* Volume = *It)
		{
			return Volume;
		}
	}
	return nullptr;
}
