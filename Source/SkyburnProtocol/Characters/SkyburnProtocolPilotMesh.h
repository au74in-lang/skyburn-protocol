// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

inline UObject* SkyburnProtocolQuietLoad(UClass* Class, const TCHAR* Path)
{
	return StaticLoadObject(Class, nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

inline USkeletalMesh* SkyburnProtocolLoadPilotMesh(bool bFemale)
{
	const TCHAR* FemalePaths[] = {
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"),
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn.SKM_Quinn"),
	};
	const TCHAR* MalePaths[] = {
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"),
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"),
	};

	const TCHAR* const* Paths = bFemale ? FemalePaths : MalePaths;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(SkyburnProtocolQuietLoad(USkeletalMesh::StaticClass(), Paths[Index])))
		{
			return Mesh;
		}
	}
	return nullptr;
}

inline UClass* SkyburnProtocolLoadMannequinAnimClass()
{
	const TCHAR* Paths[] = {
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"),
		TEXT("/Game/Characters/Mannequins/Rigs/ABP_Manny.ABP_Manny_C"),
		TEXT("/Game/Characters/Mannequins/Anims/ABP_Manny.ABP_Manny_C"),
		TEXT("/Game/Characters/Mannequins/ABP_Manny.ABP_Manny_C"),
	};
	for (const TCHAR* Path : Paths)
	{
		if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, Path))
		{
			return AnimClass;
		}
	}
	return nullptr;
}

inline void SkyburnProtocolHideExtraMeshes(ACharacter* Character)
{
	if (!Character)
	{
		return;
	}

	TArray<USkeletalMeshComponent*> BodyMeshes;
	Character->GetComponents<USkeletalMeshComponent>(BodyMeshes);
	for (USkeletalMeshComponent* BodyMesh : BodyMeshes)
	{
		if (!BodyMesh)
		{
			continue;
		}
		const bool bKeep = BodyMesh == Character->GetMesh();
		if (!bKeep)
		{
			BodyMesh->SetLeaderPoseComponent(nullptr);
			BodyMesh->SetHiddenInGame(true);
			BodyMesh->SetVisibility(false);
			BodyMesh->SetSkeletalMesh(nullptr);
		}
		UE_LOG(LogTemp, Log, TEXT("PAWNMESH %s visible=%d"), *BodyMesh->GetName(), BodyMesh->IsVisible() ? 1 : 0);
	}
}

inline void SkyburnProtocolApplyPilotMaterials(USkeletalMeshComponent* MeshComp, bool bFemale)
{
	if (!MeshComp)
	{
		return;
	}

	UMaterialInterface* Master = Cast<UMaterialInterface>(SkyburnProtocolQuietLoad(UMaterialInterface::StaticClass(), TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")));
	if (!Master)
	{
		Master = Cast<UMaterialInterface>(SkyburnProtocolQuietLoad(UMaterialInterface::StaticClass(), TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
	}
	if (!Master)
	{
		return;
	}

	const TCHAR* Suit = bFemale
		? TEXT("/Game/Models/Textures/T_PilotFemale_Suit_BC.T_PilotFemale_Suit_BC")
		: TEXT("/Game/Models/Textures/T_PilotMale_Suit_BC.T_PilotMale_Suit_BC");
	UTexture* SuitTexture = Cast<UTexture>(SkyburnProtocolQuietLoad(UTexture::StaticClass(), Suit));
	const int32 Count = FMath::Max(MeshComp->GetNumMaterials(), 1);
	const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(Index, Master);
		if (!MID)
		{
			continue;
		}
		if (SuitTexture)
		{
			MID->SetTextureParameterValue(TEXT("BaseColor"), SuitTexture);
		}
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), FLinearColor(0.28f, 0.32f, 0.24f));
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.32f, 0.24f));
		MID->SetScalarParameterValue(TEXT("Roughness"), 0.58f);
		MID->SetScalarParameterValue(TEXT("Metallic"), 0.12f);
		const FString Slot = SlotNames.IsValidIndex(Index) ? SlotNames[Index].ToString() : FString::Printf(TEXT("Slot%d"), Index);
		UE_LOG(LogTemp, Log, TEXT("PILOTMAT slot=%s material=%s suit=1"), *Slot, *MID->GetName());
	}
}

inline void SkyburnProtocolApplyPilotMesh(ACharacter* Character, bool bFemale)
{
	if (!Character || !Character->GetMesh() || !Character->GetCapsuleComponent())
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	MeshComp->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	if (USkeletalMesh* Pilot = SkyburnProtocolLoadPilotMesh(bFemale))
	{
		MeshComp->SetSkeletalMesh(Pilot);
		MeshComp->SetVisibility(true);
		MeshComp->SetHiddenInGame(false);
		Character->GetCapsuleComponent()->SetHiddenInGame(true);
		SkyburnProtocolApplyPilotMaterials(MeshComp, bFemale);
		if (UClass* AnimClass = SkyburnProtocolLoadMannequinAnimClass())
		{
			MeshComp->SetAnimInstanceClass(AnimClass);
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->InitAnim(true);
			UE_LOG(LogTemp, Log, TEXT("ANIM abp=%s mesh=%s mode=%d"), *AnimClass->GetName(), *Pilot->GetName(), static_cast<int32>(MeshComp->GetAnimationMode()));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ANIM abp=missing mesh=%s"), *Pilot->GetName());
		}
		SkyburnProtocolHideExtraMeshes(Character);
		UE_LOG(LogTemp, Log, TEXT("ANIM helmet=skipped no standalone helmet mesh"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("ANIM mannequin missing; custom pilot meshes stay unused"));
	MeshComp->SetVisibility(false);
	Character->GetCapsuleComponent()->SetHiddenInGame(false);
	Character->GetCapsuleComponent()->SetVisibility(true);
	SkyburnProtocolHideExtraMeshes(Character);
}
