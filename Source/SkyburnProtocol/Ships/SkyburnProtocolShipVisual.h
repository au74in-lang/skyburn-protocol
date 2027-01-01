// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"

/** Fit an assembled Loan Skiff to about 12 m long and 3 m tall, nose toward spawn. */
inline FBox SkyburnProtocolMeshBounds(AActor* Ship)
{
	FBox Bounds(ForceInit);
	TArray<UStaticMeshComponent*> Meshes;
	Ship->GetComponents<UStaticMeshComponent>(Meshes);
	for (UStaticMeshComponent* MeshComp : Meshes)
	{
		if (MeshComp && MeshComp->GetStaticMesh() && MeshComp->IsVisible() && !MeshComp->bHiddenInGame)
		{
			MeshComp->UpdateBounds();
			const FBox PartBox = MeshComp->Bounds.GetBox();
			Bounds += PartBox;
			UE_LOG(LogTemp, Log, TEXT("SHIPMESH part=%s minZ=%.1f maxZ=%.1f"), *MeshComp->GetName(), PartBox.Min.Z, PartBox.Max.Z);
		}
	}
	return Bounds;
}

inline void SkyburnProtocolSnapLoanSkiffToFloor(AActor* Ship);

inline void SkyburnProtocolFitLoanSkiff(AActor* Ship, UStaticMeshComponent* Hull, UStaticMeshComponent* Canopy, UStaticMeshComponent* EngineL)
{
	if (!Ship || !Hull)
	{
		return;
	}

	Ship->SetActorScale3D(FVector::OneVector);
	Ship->SetActorRotation(FRotator::ZeroRotator);
	TArray<UStaticMeshComponent*> ResetMeshes;
	Ship->GetComponents<UStaticMeshComponent>(ResetMeshes);
	for (UStaticMeshComponent* MeshComp : ResetMeshes)
	{
		if (MeshComp && MeshComp->GetStaticMesh())
		{
			MeshComp->SetRelativeScale3D(FVector::OneVector);
		}
	}
	Ship->UpdateComponentTransforms();

	const FBox Bounds = SkyburnProtocolMeshBounds(Ship);
	FVector Size = Bounds.GetSize();
	if (Size.Z > Size.X && Size.Z > Size.Y)
	{
		Ship->AddActorLocalRotation(FRotator(-90.f, 0.f, 0.f));
	}
	else if (Size.Y > Size.X && Size.Y > Size.Z)
	{
		Ship->AddActorLocalRotation(FRotator(0.f, -90.f, 0.f));
	}

	Ship->UpdateComponentTransforms();
	const FBox Oriented = SkyburnProtocolMeshBounds(Ship);
	Size = Oriented.GetSize();
	const float Length = FMath::Max(Size.X, 1.f);
	const float Height = FMath::Max(Size.Z, 1.f);
	const float LengthScale = 1200.f / Length;
	const float HeightScale = 300.f / Height;
	Hull->SetRelativeScale3D(FVector(LengthScale, LengthScale, HeightScale));
	Ship->SetActorScale3D(FVector::OneVector);

	if (Canopy && EngineL)
	{
		const FVector Nose = Canopy->GetComponentLocation();
		const FVector Tail = EngineL->GetComponentLocation();
		if (Nose.X > Tail.X)
		{
			Ship->AddActorWorldRotation(FRotator(0.f, 180.f, 0.f));
		}
	}
	else
	{
		Ship->SetActorRotation(FRotator(0.f, 180.f, 0.f));
	}

	SkyburnProtocolSnapLoanSkiffToFloor(Ship);
}

inline void SkyburnProtocolSnapLoanSkiffToFloor(AActor* Ship)
{
	if (!Ship || !Ship->GetWorld())
	{
		return;
	}

	Ship->UpdateComponentTransforms();
	const FBox Fitted = SkyburnProtocolMeshBounds(Ship);
	const FVector Start(Fitted.GetCenter().X, Fitted.GetCenter().Y, Fitted.Max.Z + 50.f);
	const FVector End(Start.X, Start.Y, Fitted.Min.Z - 400.f);
	FHitResult FloorHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolShipSnap), false, Ship);
	float FloorZ = 0.f;
	if (Ship->GetWorld()->LineTraceSingleByChannel(FloorHit, Start, End, ECC_WorldStatic, Params) && FloorHit.bBlockingHit)
	{
		FloorZ = FloorHit.ImpactPoint.Z;
	}

	FVector Location = Ship->GetActorLocation();
	Location.Z += (FloorZ + 2.f) - Fitted.Min.Z;
	Ship->SetActorLocation(Location);
	Ship->UpdateComponentTransforms();
	const FBox Snapped = SkyburnProtocolMeshBounds(Ship);
	UE_LOG(LogTemp, Log, TEXT("SHIPMESH fitted size=(%.0f,%.0f,%.0f) yaw=%.0f bottom=%.1f floor=%.1f"),
		Snapped.GetSize().X, Snapped.GetSize().Y, Snapped.GetSize().Z, Ship->GetActorRotation().Yaw, Snapped.Min.Z, FloorZ);
}

inline void SkyburnProtocolPaintLoanSkiff(UStaticMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return;
	}

	UMaterialInterface* Paint = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Game/Materials/MI_ShipPaint_LoanSkiff.MI_ShipPaint_LoanSkiff"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	if (!Paint)
	{
		Paint = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Game/Materials/M_SkyburnProtocolShipPaint.M_SkyburnProtocolShipPaint"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
	if (!Paint)
	{
		Paint = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
	if (!Paint)
	{
		return;
	}

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Paint, MeshComp);
	if (MID)
	{
		MeshComp->SetMaterial(0, MID);
	}
	if (!MID)
	{
		MeshComp->SetMaterial(0, Paint);
		return;
	}
	const FString Part = MeshComp->GetName();
	FLinearColor HullPaint(0.80f, 0.82f, 0.84f);
	if (Part.Contains(TEXT("Canopy")))
	{
		HullPaint = FLinearColor(0.12f, 0.32f, 0.36f);
	}
	else if (Part.Contains(TEXT("Engine")))
	{
		HullPaint = FLinearColor(0.88f, 0.46f, 0.18f);
	}
	else if (Part.Contains(TEXT("Gear")))
	{
		HullPaint = FLinearColor(0.28f, 0.29f, 0.30f);
	}
	MID->SetVectorParameterValue(TEXT("PaintColor"), HullPaint);
	MID->SetVectorParameterValue(TEXT("BaseColorTint"), HullPaint);
	MID->SetVectorParameterValue(TEXT("Color"), HullPaint);
	MID->SetScalarParameterValue(TEXT("Metallic"), Part.Contains(TEXT("Canopy")) ? 0.10f : 0.22f);
	MID->SetScalarParameterValue(TEXT("Roughness"), Part.Contains(TEXT("Canopy")) ? 0.24f : 0.64f);
	MID->SetScalarParameterValue(TEXT("NormalStrength"), 0.f);
	MeshComp->SetVisibility(true);
	MeshComp->SetHiddenInGame(false);
	UE_LOG(LogTemp, Log, TEXT("SHIPMAT %s paint=%s"), *MeshComp->GetName(), *MID->GetName());
}
