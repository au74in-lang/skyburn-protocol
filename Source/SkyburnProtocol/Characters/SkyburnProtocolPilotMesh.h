// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "Characters/Animation/SkyburnProtocolPilotAnimInstance.h"
#include "Animation/Skeleton.h"

inline UObject* SkyburnProtocolQuietLoad(UClass* Class, const TCHAR* Path)
{
	return StaticLoadObject(Class, nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

inline USkeletalMesh* SkyburnProtocolLoadPilotMesh(bool bFemale)
{
	const TCHAR* Primary = bFemale
		? TEXT("/Game/Models/Characters/SKM_PilotFemale.SKM_PilotFemale")
		: TEXT("/Game/Models/Characters/SKM_PilotMale.SKM_PilotMale");
	const TCHAR* Secondary = bFemale
		? TEXT("/Game/Models/Characters/SKM_PilotMale.SKM_PilotMale")
		: TEXT("/Game/Models/Characters/SKM_PilotFemale.SKM_PilotFemale");

	if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(SkyburnProtocolQuietLoad(USkeletalMesh::StaticClass(), Primary)))
	{
		return Mesh;
	}
	return Cast<USkeletalMesh>(SkyburnProtocolQuietLoad(USkeletalMesh::StaticClass(), Secondary));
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

	const TCHAR* Skin = bFemale
		? TEXT("/Game/Models/Textures/T_PilotFemale_Skin_BC.T_PilotFemale_Skin_BC")
		: TEXT("/Game/Models/Textures/T_PilotMale_Skin_BC.T_PilotMale_Skin_BC");
	const TCHAR* Suit = bFemale
		? TEXT("/Game/Models/Textures/T_PilotFemale_Suit_BC.T_PilotFemale_Suit_BC")
		: TEXT("/Game/Models/Textures/T_PilotMale_Suit_BC.T_PilotMale_Suit_BC");
	const TCHAR* Maps[] = {
		Skin,
		Suit,
		TEXT("/Game/Models/Textures/T_PilotHair_BC.T_PilotHair_BC"),
		TEXT("/Game/Models/Textures/T_PilotShoes_BC.T_PilotShoes_BC"),
	};

	const int32 Count = FMath::Max(MeshComp->GetNumMaterials(), 1);
	const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(Index, Master);
		if (!MID)
		{
			continue;
		}

		const FString Slot = SlotNames.IsValidIndex(Index) ? SlotNames[Index].ToString() : FString::Printf(TEXT("Slot%d"), Index);
		const FString SlotLower = Slot.ToLower();
		const TCHAR* Path = Suit;
		FLinearColor Tint(0.22f, 0.26f, 0.30f);
		float Roughness = 0.62f;
		float Metallic = 0.08f;
		if (SlotLower.Contains(TEXT("skin")))
		{
			Path = Skin;
			Tint = FLinearColor(1.f, 1.f, 1.f);
			Roughness = 0.55f;
			Metallic = 0.02f;
		}
		else if (SlotLower.Contains(TEXT("hair")))
		{
			Path = Maps[2];
			Tint = FLinearColor(0.12f, 0.09f, 0.07f);
			Roughness = 0.7f;
			Metallic = 0.02f;
		}
		else if (SlotLower.Contains(TEXT("helmet")))
		{
			Path = Suit;
			Tint = FLinearColor(0.08f, 0.09f, 0.10f);
			Roughness = 0.28f;
			Metallic = 0.45f;
		}
		else if (SlotLower.Contains(TEXT("shoe")))
		{
			Path = Maps[3];
			Tint = FLinearColor(0.08f, 0.08f, 0.09f);
			Roughness = 0.75f;
			Metallic = 0.04f;
		}

		if (UTexture* Texture = Cast<UTexture>(SkyburnProtocolQuietLoad(UTexture::StaticClass(), Path)))
		{
			MID->SetTextureParameterValue(TEXT("BaseColor"), Texture);
		}
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), Tint);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		UE_LOG(LogTemp, Log, TEXT("PILOTMAT slot=%s material=%s map=%s"), *Slot, *MID->GetName(), Path);
	}
}

inline UAnimSequence* SkyburnProtocolFindPilotAnim(const TCHAR* Token)
{
	const TCHAR* Paths[] = {
		TEXT("/Game/Models/Characters/SKM_PilotMaleA_Idle.SKM_PilotMaleA_Idle"),
		TEXT("/Game/Models/Characters/A_Idle.A_Idle"),
	};
	(void)Paths;
	const FString Needle(Token);
	const TCHAR* Candidates[] = {
		TEXT("/Game/Models/Characters/A_Idle.A_Idle"),
		TEXT("/Game/Models/Characters/A_Walk.A_Walk"),
		TEXT("/Game/Models/Characters/A_Run.A_Run"),
		TEXT("/Game/Models/Characters/SKM_PilotMale_A_Idle.SKM_PilotMale_A_Idle"),
		TEXT("/Game/Models/Characters/SKM_PilotMaleA_Idle.SKM_PilotMaleA_Idle"),
		TEXT("/Game/Models/Characters/SKM_PilotMale_A_Walk.SKM_PilotMale_A_Walk"),
		TEXT("/Game/Models/Characters/SKM_PilotMaleA_Walk.SKM_PilotMaleA_Walk"),
		TEXT("/Game/Models/Characters/A_Walk.A_Walk"),
		TEXT("/Game/Models/Characters/SKM_PilotMale_A_Run.SKM_PilotMale_A_Run"),
		TEXT("/Game/Models/Characters/SKM_PilotMaleA_Run.SKM_PilotMaleA_Run"),
		TEXT("/Game/Models/Characters/A_Run.A_Run"),
		TEXT("/Game/Models/Characters/SKM_PilotFemale_A_Idle.SKM_PilotFemale_A_Idle"),
		TEXT("/Game/Models/Characters/SKM_PilotFemale_A_Walk.SKM_PilotFemale_A_Walk"),
		TEXT("/Game/Models/Characters/SKM_PilotFemale_A_Run.SKM_PilotFemale_A_Run"),
	};
	for (const TCHAR* Path : Candidates)
	{
		if (!FString(Path).Contains(Needle))
		{
			continue;
		}
		if (UAnimSequence* Seq = Cast<UAnimSequence>(SkyburnProtocolQuietLoad(UAnimSequence::StaticClass(), Path)))
		{
			return Seq;
		}
	}
	return nullptr;
}

inline void SkyburnProtocolApplyPilotMesh(ACharacter* Character, bool bFemale)
{
	if (!Character || !Character->GetMesh() || !Character->GetCapsuleComponent())
	{
		return;
	}

	if (USkeletalMesh* Pilot = SkyburnProtocolLoadPilotMesh(bFemale))
	{
		USkeletalMeshComponent* MeshComp = Character->GetMesh();
		MeshComp->SetSkeletalMesh(Pilot);
		MeshComp->SetVisibility(true);
		Character->GetCapsuleComponent()->SetHiddenInGame(true);
		SkyburnProtocolApplyPilotMaterials(MeshComp, bFemale);
		MeshComp->SetAnimInstanceClass(USkyburnProtocolPilotAnimInstance::StaticClass());
		MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComp->InitAnim(true);
		UAnimSequence* Idle = SkyburnProtocolFindPilotAnim(TEXT("Idle"));
		if (USkyburnProtocolPilotAnimInstance* PilotAnim = Cast<USkyburnProtocolPilotAnimInstance>(MeshComp->GetAnimInstance()))
		{
			PilotAnim->SetLocomotion(Idle, 0.f);
			PilotAnim->LogClipState(MeshComp, Idle);
		}
		UE_LOG(LogTemp, Log, TEXT("ANIM playing=%s"), Idle ? *Idle->GetName() : TEXT("procedural"));
		return;
	}

	Character->GetMesh()->SetVisibility(false);
	Character->GetCapsuleComponent()->SetHiddenInGame(false);
	Character->GetCapsuleComponent()->SetVisibility(true);
}
