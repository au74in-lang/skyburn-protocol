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

/** Fit an assembled Loan Skiff to about 12 m long and 3 m tall, nose toward spawn. */
inline FBox SkyburnProtocolMeshBounds(AActor* Ship)
{
	FBox Bounds(ForceInit);
	TArray<UStaticMeshComponent*> Meshes;
	Ship->GetComponents<UStaticMeshComponent>(Meshes);
	for (UStaticMeshComponent* MeshComp : Meshes)
	{
		if (MeshComp && MeshComp->GetStaticMesh() && MeshComp->IsVisible())
		{
			MeshComp->UpdateBounds();
			Bounds += MeshComp->Bounds.GetBox();
		}
	}
	return Bounds;
}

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

	Ship->UpdateComponentTransforms();
	FBox Fitted = SkyburnProtocolMeshBounds(Ship);
	FVector Location = Ship->GetActorLocation();
	Location.Z += 2.f - Fitted.Min.Z;
	Ship->SetActorLocation(Location);
	Ship->UpdateComponentTransforms();
	Fitted = SkyburnProtocolMeshBounds(Ship);
	UE_LOG(LogTemp, Log, TEXT("SHIPMESH fitted size=(%.0f,%.0f,%.0f) yaw=%.0f bottom=%.1f"),
		Fitted.GetSize().X, Fitted.GetSize().Y, Fitted.GetSize().Z, Ship->GetActorRotation().Yaw, Fitted.Min.Z);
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

	UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(0, Paint);
	if (!MID)
	{
		MeshComp->SetMaterial(0, Paint);
		return;
	}
	const FString Part = MeshComp->GetName();
	FLinearColor PaintColor(0.58f, 0.60f, 0.62f);
	if (Part.Contains(TEXT("Canopy")))
	{
		PaintColor = FLinearColor(0.08f, 0.14f, 0.18f);
	}
	else if (Part.Contains(TEXT("Engine")))
	{
		PaintColor = FLinearColor(0.16f, 0.17f, 0.18f);
	}
	else if (Part.Contains(TEXT("Gear")))
	{
		PaintColor = FLinearColor(0.10f, 0.10f, 0.11f);
	}
	MID->SetVectorParameterValue(TEXT("PaintColor"), PaintColor);
	MID->SetVectorParameterValue(TEXT("BaseColorTint"), PaintColor);
	MID->SetVectorParameterValue(TEXT("Color"), PaintColor);
	MID->SetScalarParameterValue(TEXT("Metallic"), Part.Contains(TEXT("Canopy")) ? 0.15f : 0.55f);
	MID->SetScalarParameterValue(TEXT("Roughness"), Part.Contains(TEXT("Canopy")) ? 0.18f : 0.48f);
	MID->SetScalarParameterValue(TEXT("NormalStrength"), 0.f);
	MeshComp->SetVisibility(true);
	MeshComp->SetHiddenInGame(false);
	UE_LOG(LogTemp, Log, TEXT("SHIPMAT %s paint=%s"), *MeshComp->GetName(), *MID->GetName());
}
