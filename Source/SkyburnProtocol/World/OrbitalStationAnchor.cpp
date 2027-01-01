// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/OrbitalStationAnchor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AOrbitalStationAnchor::AOrbitalStationAnchor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Beacon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beacon"));
	SetRootComponent(Beacon);
	Beacon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beacon->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Beacon->SetStaticMesh(SphereMesh.Object);
		Beacon->SetRelativeScale3D(FVector(4.f, 4.f, 1.2f));
	}
}

void AOrbitalStationAnchor::Configure(FName InPlotId, ESkyburnProtocolHomeTier InMinTier)
{
	PlotId = InPlotId;
	MinHomeTier = InMinTier;

	if (UMaterialInstanceDynamic* MID = Beacon ? Beacon->CreateAndSetMaterialInstanceDynamic(0) : nullptr)
	{
		const FLinearColor Color = (InMinTier == ESkyburnProtocolHomeTier::T4)
			? FLinearColor(0.55f, 0.72f, 0.95f)
			: FLinearColor(0.72f, 0.78f, 0.55f);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
	}

#if WITH_EDITOR
	SetActorLabel(FString::Printf(TEXT("Orbital_%s"), *PlotId.ToString()));
#endif
}

AOrbitalStationAnchor* AOrbitalStationAnchor::FindForPlot(const UObject* WorldContext, FName PlotId)
{
	if (!WorldContext || PlotId.IsNone())
	{
		return nullptr;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AOrbitalStationAnchor> It(World); It; ++It)
	{
		if (AOrbitalStationAnchor* Anchor = *It)
		{
			if (Anchor->PlotId == PlotId)
			{
				return Anchor;
			}
		}
	}
	return nullptr;
}
