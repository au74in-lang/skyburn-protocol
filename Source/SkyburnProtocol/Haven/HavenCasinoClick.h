// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Haven/HavenMeshUtil.h"

/** Named click target. Art sockets win; otherwise a box is spawned at Fallback. */
inline UBoxComponent* HavenEnsureClickBox(AActor* Owner, USceneComponent* Attach, FName Id, const FVector& Fallback, const FVector& Extent)
{
	if (!Owner || !Attach)
	{
		return nullptr;
	}
	UBoxComponent* Box = NewObject<UBoxComponent>(Owner, Id);
	Box->SetupAttachment(Attach);
	Box->RegisterComponent();
	Box->SetBoxExtent(Extent);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Box->SetHiddenInGame(false);
	if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Attach))
	{
		if (Mesh->DoesSocketExist(Id))
		{
			Box->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Id);
			return Box;
		}
	}
	Box->SetRelativeLocation(Fallback);
	return Box;
}

inline UStaticMeshComponent* HavenEnsureChipMesh(AActor* Owner, USceneComponent* Attach, FName Id, const FVector& Fallback, const FLinearColor& Color)
{
	UStaticMeshComponent* Chip = NewObject<UStaticMeshComponent>(Owner, Id);
	Chip->SetupAttachment(Attach);
	Chip->RegisterComponent();
	HavenApplyGreyboxMesh(Chip, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.12f, 0.12f, 0.04f), Color);
	if (UStaticMesh* Real = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_ChipStack.SM_Haven_ChipStack")))
	{
		Chip->SetStaticMesh(Real);
		Chip->SetRelativeScale3D(FVector(0.35f));
	}
	if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Attach))
	{
		if (Mesh->DoesSocketExist(Id))
		{
			Chip->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Id);
		}
		else
		{
			Chip->SetRelativeLocation(Fallback);
		}
	}
	else
	{
		Chip->SetRelativeLocation(Fallback);
	}
	Chip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Chip->SetCollisionResponseToAllChannels(ECR_Ignore);
	Chip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	return Chip;
}

inline FLinearColor HavenChipColor(int32 Denom)
{
	switch (Denom)
	{
	case 1000: return FLinearColor(0.11f, 0.60f, 0.34f);
	case 5000: return FLinearColor(0.14f, 0.44f, 0.82f);
	case 10000: return FLinearColor(0.80f, 0.18f, 0.20f);
	case 25000: return FLinearColor(0.82f, 0.25f, 0.58f);
	case 50000: return FLinearColor(0.88f, 0.68f, 0.20f);
	case 100000: return FLinearColor(0.12f, 0.12f, 0.14f);
	default: return FLinearColor(0.4f, 0.4f, 0.4f);
	}
}
