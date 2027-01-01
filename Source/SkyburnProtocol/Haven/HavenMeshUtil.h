// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

inline UStaticMesh* HavenLoadShape(const TCHAR* Path)
{
	return LoadObject<UStaticMesh>(nullptr, Path);
}

inline void HavenApplyGreyboxMesh(UStaticMeshComponent* Mesh, const TCHAR* ShapePath, const FVector& Scale, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return;
	}
	const bool bHadMesh = (Mesh->GetStaticMesh() != nullptr);
	if (!bHadMesh)
	{
		if (UStaticMesh* Shape = HavenLoadShape(ShapePath))
		{
			Mesh->SetStaticMesh(Shape);
		}
		Mesh->SetWorldScale3D(Scale);
	}
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	if (!bHadMesh)
	{
		if (UMaterialInterface* Base = Mesh->GetMaterial(0))
		{
			if (UMaterialInstanceDynamic* Mid = Mesh->CreateDynamicMaterialInstance(0, Base))
			{
				Mid->SetVectorParameterValue(TEXT("Color"), Color);
				Mid->SetVectorParameterValue(TEXT("Tint"), Color);
			}
		}
	}
}

inline UTextRenderComponent* HavenMakeLabel(AActor* Owner, USceneComponent* Attach, const FName& Name, const FVector& RelLoc, float Size = 18.f)
{
	UTextRenderComponent* Text = Owner->CreateDefaultSubobject<UTextRenderComponent>(Name);
	Text->SetupAttachment(Attach);
	Text->SetRelativeLocation(RelLoc);
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetWorldSize(Size);
	Text->SetTextRenderColor(FColor::White);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Text;
}
