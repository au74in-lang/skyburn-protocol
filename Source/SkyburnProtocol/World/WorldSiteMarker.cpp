// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/WorldSiteMarker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AWorldSiteMarker::AWorldSiteMarker()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
}

void AWorldSiteMarker::Configure(FName InMarkerId, ESkyburnProtocolWorldSiteKind InKind, const FLinearColor& Color, const FVector& Scale)
{
	MarkerId = InMarkerId;
	Kind = InKind;
	SetActorScale3D(Scale);

	if (!Mesh)
	{
		return;
	}

	if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")))
	{
		Mesh->SetMaterial(0, Master);
	}
	if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
		MID->SetScalarParameterValue(TEXT("Roughness"), 0.7f);
		MID->SetScalarParameterValue(TEXT("Metallic"), 0.06f);
	}

#if WITH_EDITOR
	SetActorLabel(MarkerId.IsNone() ? TEXT("WorldSite") : MarkerId.ToString());
#endif
}

AWorldSiteMarker* AWorldSiteMarker::FindById(const UObject* WorldContext, FName MarkerId)
{
	if (!WorldContext || MarkerId.IsNone())
	{
		return nullptr;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AWorldSiteMarker> It(World); It; ++It)
	{
		if (AWorldSiteMarker* Marker = *It)
		{
			if (Marker->MarkerId == MarkerId)
			{
				return Marker;
			}
		}
	}
	return nullptr;
}

FVector AWorldSiteMarker::LocationOr(const UObject* WorldContext, FName MarkerId, const FVector& Fallback, float ZOffset)
{
	if (AWorldSiteMarker* Marker = FindById(WorldContext, MarkerId))
	{
		return Marker->GetActorLocation() + FVector(0.f, 0.f, ZOffset);
	}
	return Fallback;
}

void AWorldSiteMarker::FindByKind(const UObject* WorldContext, ESkyburnProtocolWorldSiteKind Kind, TArray<AWorldSiteMarker*>& OutMarkers)
{
	OutMarkers.Reset();
	if (!WorldContext)
	{
		return;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AWorldSiteMarker> It(World); It; ++It)
	{
		if (AWorldSiteMarker* Marker = *It)
		{
			if (Marker->Kind == Kind)
			{
				OutMarkers.Add(Marker);
			}
		}
	}
}
