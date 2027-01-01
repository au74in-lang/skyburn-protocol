// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/SkyburnProtocolHavenOutskirts.h"
#include "World/WorldLayoutActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ASkyburnProtocolHavenOutskirts::ASkyburnProtocolHavenOutskirts()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ASkyburnProtocolHavenOutskirts::EnsureInWorld(UWorld* World)
{
	if (!World)
	{
		return;
	}
	// Authored maps such as L_Haven_Island already contain the island; do not add the old hub outskirts.
	if (AWorldLayoutActor::WorldHasAuthoredLandscape(World))
	{
		return;
	}
	for (TActorIterator<ASkyburnProtocolHavenOutskirts> It(World); It; ++It)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ASkyburnProtocolHavenOutskirts>(ASkyburnProtocolHavenOutskirts::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

UHierarchicalInstancedStaticMeshComponent* ASkyburnProtocolHavenOutskirts::MakeInstances(const TCHAR* Name, const FLinearColor& Color, bool bCollision, float CullDistance)
{
	UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(GetRootComponent());
	Comp->SetMobility(EComponentMobility::Static);
	Comp->RegisterComponent();
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		Comp->SetStaticMesh(Cube);
	}
	Comp->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(bCollision);
	Comp->SetCullDistances(CullDistance * 0.65f, CullDistance);
	if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")))
	{
		Comp->SetMaterial(0, Master);
	}
	if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
		MID->SetScalarParameterValue(TEXT("Roughness"), 0.82f);
	}
	return Comp;
}

void ASkyburnProtocolHavenOutskirts::BeginPlay()
{
	Super::BeginPlay();
	Build();
}

void ASkyburnProtocolHavenOutskirts::Build()
{
	if (bBuilt || !GetWorld())
	{
		return;
	}
	bBuilt = true;

	Hills = MakeInstances(TEXT("Hills"), FLinearColor(0.28f, 0.26f, 0.22f), true, 28000.f);
	Rocks = MakeInstances(TEXT("Rocks"), FLinearColor(0.34f, 0.32f, 0.28f), true, 18000.f);
	Containers = MakeInstances(TEXT("Containers"), FLinearColor(0.42f, 0.28f, 0.16f), true, 16000.f);
	Lights = MakeInstances(TEXT("StreetLights"), FLinearColor(0.18f, 0.18f, 0.2f), false, 14000.f);

	// Hills and ridges sit outside the 120 m plaza so the spawn view stays clear.
	for (int32 i = 0; i < 18; ++i)
	{
		const float Angle = FMath::DegreesToRadians(i * 20.f + 8.f);
		const float Radius = 9000.f + (i % 4) * 1400.f;
		const FVector Loc(FMath::Cos(Angle) * Radius + 1800.f, FMath::Sin(Angle) * Radius - 2200.f, 80.f + (i % 3) * 70.f);
		const FVector Scale(18.f + (i % 5) * 4.f, 14.f + (i % 3) * 3.f, 3.2f + (i % 4) * 1.1f);
		Hills->AddInstance(FTransform(FRotator(0.f, i * 17.f, 0.f), Loc, Scale));
	}

	for (int32 i = 0; i < 24; ++i)
	{
		const float Angle = FMath::DegreesToRadians(i * 15.f);
		const float Radius = 7200.f + (i % 5) * 500.f;
		const FVector Loc(FMath::Cos(Angle) * Radius + 1600.f, FMath::Sin(Angle) * Radius - 1800.f, 40.f);
		Rocks->AddInstance(FTransform(FRotator(i * 11.f, i * 23.f, 0.f), Loc, FVector(1.4f + (i % 3) * 0.4f, 1.1f, 0.9f + (i % 2) * 0.5f)));
	}

	// Cargo and pads sit off the hangar axis (spawn looks +X toward the hangar).
	const FVector Crates[] = {
		FVector(600.f, -4200.f, 60.f), FVector(900.f, -4500.f, 60.f), FVector(400.f, -200.f, 60.f),
		FVector(4200.f, -400.f, 60.f), FVector(4500.f, -800.f, 60.f), FVector(-800.f, -3600.f, 60.f)
	};
	for (const FVector& Loc : Crates)
	{
		Containers->AddInstance(FTransform(FRotator::ZeroRotator, Loc, FVector(2.2f, 1.2f, 1.2f)));
	}

	const FVector Lamps[] = {
		FVector(800.f, -1400.f, 0.f), FVector(800.f, -3000.f, 0.f), FVector(1800.f, -800.f, 0.f),
		FVector(1800.f, -3600.f, 0.f), FVector(3200.f, -3600.f, 0.f), FVector(3200.f, -800.f, 0.f)
	};
	for (const FVector& Loc : Lamps)
	{
		Lights->AddInstance(FTransform(FRotator::ZeroRotator, Loc + FVector(0.f, 0.f, 180.f), FVector(0.12f, 0.12f, 3.6f)));
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto PlaceBlock = [this, &Params](const FVector& Loc, const FVector& Scale, const FLinearColor& Color)
	{
		if (AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			if (UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent())
			{
				Mesh->SetMobility(EComponentMobility::Static);
				if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
				{
					Mesh->SetStaticMesh(Cube);
				}
				Mesh->SetWorldScale3D(Scale);
				Mesh->SetCastShadow(true);
				if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					MID->SetVectorParameterValue(TEXT("Color"), Color);
					MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
				}
			}
		}
	};

	// Landing pads and a couple of parked hull blocks, south and east of the plaza.
	PlaceBlock(FVector(-400.f, -4800.f, 12.f), FVector(16.f, 16.f, 0.2f), FLinearColor(0.22f, 0.23f, 0.25f));
	PlaceBlock(FVector(4600.f, -4200.f, 12.f), FVector(16.f, 16.f, 0.2f), FLinearColor(0.22f, 0.23f, 0.25f));
	PlaceBlock(FVector(-400.f, -4800.f, 90.f), FVector(6.f, 2.2f, 1.1f), FLinearColor(0.55f, 0.56f, 0.58f));
	PlaceBlock(FVector(4600.f, -4200.f, 90.f), FVector(5.4f, 2.0f, 1.0f), FLinearColor(0.62f, 0.48f, 0.28f));

	// Walkway, antenna, fuel tanks, and two lit buildings away from the spawn sightline.
	PlaceBlock(FVector(1200.f, -4800.f, 40.f), FVector(18.f, 1.4f, 0.15f), FLinearColor(0.3f, 0.31f, 0.33f));
	PlaceBlock(FVector(5000.f, -1800.f, 420.f), FVector(0.25f, 0.25f, 8.4f), FLinearColor(0.4f, 0.42f, 0.45f));
	PlaceBlock(FVector(5000.f, -1800.f, 860.f), FVector(1.6f, 0.12f, 0.12f), FLinearColor(0.7f, 0.72f, 0.74f));
	PlaceBlock(FVector(-1200.f, -1200.f, 140.f), FVector(1.6f, 1.6f, 2.8f), FLinearColor(0.55f, 0.42f, 0.18f));
	PlaceBlock(FVector(-1500.f, -1200.f, 140.f), FVector(1.6f, 1.6f, 2.8f), FLinearColor(0.55f, 0.42f, 0.18f));
	PlaceBlock(FVector(800.f, 200.f, 180.f), FVector(8.f, 6.f, 3.6f), FLinearColor(0.26f, 0.28f, 0.32f));
	PlaceBlock(FVector(4600.f, 400.f, 200.f), FVector(7.f, 5.5f, 4.0f), FLinearColor(0.24f, 0.26f, 0.3f));
	PlaceBlock(FVector(800.f, 200.f, 250.f), FVector(0.2f, 1.2f, 0.8f), FLinearColor(0.95f, 0.82f, 0.4f));
	PlaceBlock(FVector(4600.f, 400.f, 280.f), FVector(0.2f, 1.2f, 0.8f), FLinearColor(0.55f, 0.82f, 0.95f));

	if (ATextRenderActor* Sign = GetWorld()->SpawnActor<ATextRenderActor>(ATextRenderActor::StaticClass(), FVector(1400.f, -700.f, 220.f), FRotator(0.f, 180.f, 0.f), Params))
	{
		if (UTextRenderComponent* Text = Sign->GetTextRender())
		{
			Text->SetText(FText::FromString(TEXT("HAVEN DOCKS")));
			Text->SetWorldSize(42.f);
			Text->SetTextRenderColor(FColor(230, 220, 190));
			Text->SetCastShadow(false);
		}
	}

	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Loc = Lamps[i] + FVector(0.f, 0.f, 360.f);
		if (APointLight* Light = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Light->GetLightComponent()))
			{
				Comp->SetIntensity(1800.f);
				Comp->SetAttenuationRadius(900.f);
				Comp->SetCastShadows(false);
				Comp->SetLightColor(FLinearColor(1.f, 0.86f, 0.62f));
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("HAVENOUTSKIRTS built"));
}
