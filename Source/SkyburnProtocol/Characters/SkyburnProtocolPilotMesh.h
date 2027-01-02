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
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/TextRenderComponent.h"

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
		TEXT("/Game/Art/Characters/PilotRetarget/SKM_Pilot_Male.SKM_Pilot_Male"),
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
		TEXT("/Game/Pilot_ABP_Unarmed.Pilot_ABP_Unarmed_C"),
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

inline void SkyburnProtocolApplyPilotMaterials(USkeletalMeshComponent* MeshComp, bool bFemale, const FLinearColor& SuitColor)
{
	if (!MeshComp)
	{
		return;
	}

	const int32 Count = FMath::Max(MeshComp->GetNumMaterials(), 1);
	const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UMaterialInterface* SourceMat = MeshComp->GetMaterial(Index);
		const FString SlotHint = SlotNames.IsValidIndex(Index) ? SlotNames[Index].ToString() : FString();
		const bool bMissingPilotMat = !SourceMat || SourceMat->GetName().Contains(TEXT("WorldGrid")) || SourceMat->GetName().Contains(TEXT("DefaultMaterial"));
		if (bMissingPilotMat)
		{
			const bool bHead = SlotHint.Contains(TEXT("Head"));
			const TCHAR* PilotMatPath = bFemale
				? (bHead ? TEXT("/Game/Art/Characters/Materials/M_Pilot_Female_Head.M_Pilot_Female_Head") : TEXT("/Game/Art/Characters/Materials/M_Pilot_Female_Suit.M_Pilot_Female_Suit"))
				: (bHead ? TEXT("/Game/Art/Characters/Materials/M_Pilot_Male_Head.M_Pilot_Male_Head") : TEXT("/Game/Art/Characters/Materials/M_Pilot_Male_Suit.M_Pilot_Male_Suit"));
			if (UMaterialInterface* PilotMat = Cast<UMaterialInterface>(SkyburnProtocolQuietLoad(UMaterialInterface::StaticClass(), PilotMatPath)))
			{
				MeshComp->SetMaterial(Index, PilotMat);
				SourceMat = PilotMat;
			}
		}
		if (!SourceMat)
		{
			continue;
		}
		UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(Index, SourceMat);
		if (!MID)
		{
			MeshComp->SetMaterial(Index, SourceMat);
			continue;
		}
		MID->SetVectorParameterValue(TEXT("Tint"), SuitColor);
		MID->SetVectorParameterValue(TEXT("ColorTint"), SuitColor);
		MID->SetVectorParameterValue(TEXT("BaseColorTint"), SuitColor);
		MID->SetVectorParameterValue(TEXT("Paint Tint"), SuitColor);
		const FString Slot = SlotNames.IsValidIndex(Index) ? SlotNames[Index].ToString() : FString::Printf(TEXT("Slot%d"), Index);
		UE_LOG(LogTemp, Log, TEXT("PILOTMAT slot=%s material=%s female=%d"), *Slot, *SourceMat->GetName(), bFemale ? 1 : 0);
	}
}

inline void SkyburnProtocolAttachHelmet(ACharacter* Character)
{
	USkeletalMeshComponent* MeshComp = Character ? Character->GetMesh() : nullptr;
	if (!MeshComp || MeshComp->GetBoneIndex(TEXT("head")) == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("ANIM helmet=skipped no head bone"));
		return;
	}
	TArray<UStaticMeshComponent*> Existing;
	Character->GetComponents<UStaticMeshComponent>(Existing);
	for (UStaticMeshComponent* Comp : Existing)
	{
		if (Comp && Comp->ComponentHasTag(TEXT("PilotHelmet")))
		{
			return;
		}
	}

	UStaticMesh* Sphere = Cast<UStaticMesh>(SkyburnProtocolQuietLoad(UStaticMesh::StaticClass(), TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	if (!Sphere)
	{
		return;
	}

	UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(Character, TEXT("PilotHelmet"));
	Shell->ComponentTags.Add(TEXT("PilotHelmet"));
	Shell->SetupAttachment(MeshComp, TEXT("head"));
	Shell->SetStaticMesh(Sphere);
	Shell->SetRelativeLocation(FVector(0.f, 0.f, 8.f));
	Shell->SetRelativeScale3D(FVector(0.28f, 0.26f, 0.30f));
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shell->RegisterComponent();

	UStaticMeshComponent* Visor = NewObject<UStaticMeshComponent>(Character, TEXT("PilotVisor"));
	Visor->ComponentTags.Add(TEXT("PilotHelmet"));
	Visor->SetupAttachment(Shell);
	Visor->SetStaticMesh(Sphere);
	Visor->SetRelativeLocation(FVector(8.f, 0.f, 2.f));
	Visor->SetRelativeScale3D(FVector(0.55f, 0.85f, 0.45f));
	Visor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visor->RegisterComponent();

	UMaterialInterface* Base = Cast<UMaterialInterface>(SkyburnProtocolQuietLoad(UMaterialInterface::StaticClass(), TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
	if (Base)
	{
		if (UMaterialInstanceDynamic* ShellMID = Shell->CreateDynamicMaterialInstance(0, Base))
		{
			ShellMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.13f, 0.14f));
		}
		if (UMaterialInstanceDynamic* VisorMID = Visor->CreateDynamicMaterialInstance(0, Base))
		{
			VisorMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.12f, 0.16f));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("ANIM helmet=attached"));
}

inline void SkyburnProtocolAttachNameLabel(ACharacter* Character, const FString& Name, float LabelHeight = 90.f)
{
	if (!Character || Name.IsEmpty())
	{
		return;
	}
	UTextRenderComponent* NameLabel = nullptr;
	TArray<UTextRenderComponent*> ExistingLabels;
	Character->GetComponents<UTextRenderComponent>(ExistingLabels);
	for (UTextRenderComponent* Existing : ExistingLabels)
	{
		if (Existing && Existing->GetFName() == TEXT("NpcName"))
		{
			NameLabel = Existing;
			break;
		}
	}
	if (!NameLabel)
	{
		NameLabel = NewObject<UTextRenderComponent>(Character, TEXT("NpcName"));
		NameLabel->SetupAttachment(Character->GetCapsuleComponent());
		NameLabel->SetRelativeLocation(FVector(0.f, 0.f, LabelHeight));
		NameLabel->SetHorizontalAlignment(EHTA_Center);
		NameLabel->SetTextRenderColor(FColor(235, 230, 210));
		NameLabel->SetWorldSize(26.f);
		NameLabel->RegisterComponent();
	}
	NameLabel->SetText(FText::FromString(Name));
	NameLabel->SetHiddenInGame(false);
	NameLabel->SetVisibility(true);
	NameLabel->SetCullDistance(2000.f);

	UStaticMeshComponent* Backplate = nullptr;
	TArray<UStaticMeshComponent*> Plates;
	Character->GetComponents<UStaticMeshComponent>(Plates);
	for (UStaticMeshComponent* Plate : Plates)
	{
		if (Plate && Plate->GetFName() == TEXT("NpcNamePlate"))
		{
			Backplate = Plate;
			break;
		}
	}
	if (!Backplate)
	{
		if (UStaticMesh* Cube = Cast<UStaticMesh>(SkyburnProtocolQuietLoad(UStaticMesh::StaticClass(), TEXT("/Engine/BasicShapes/Cube.Cube"))))
		{
			Backplate = NewObject<UStaticMeshComponent>(Character, TEXT("NpcNamePlate"));
			Backplate->SetupAttachment(Character->GetCapsuleComponent());
			Backplate->SetStaticMesh(Cube);
			Backplate->SetRelativeLocation(FVector(-8.f, 0.f, LabelHeight));
			Backplate->SetRelativeScale3D(FVector(0.08f, 1.8f, 0.34f));
			Backplate->SetHiddenInGame(false);
			Backplate->SetVisibility(true);
			Backplate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Backplate->RegisterComponent();
			if (UMaterialInterface* Base = Cast<UMaterialInterface>(SkyburnProtocolQuietLoad(UMaterialInterface::StaticClass(), TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))))
			{
				if (UMaterialInstanceDynamic* PlateMID = Backplate->CreateDynamicMaterialInstance(0, Base))
				{
					PlateMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.02f, 0.02f, 0.03f));
				}
			}
		}
	}
	if (Backplate)
	{
		Backplate->SetRelativeLocation(FVector(-8.f, 0.f, LabelHeight));
		Backplate->SetHiddenInGame(false);
		Backplate->SetVisibility(true);
		Backplate->SetCullDistance(2000.f);
	}
}

inline void SkyburnProtocolApplyPilotMesh(ACharacter* Character, bool bFemale, const FLinearColor& SuitColor = FLinearColor(0.30f, 0.34f, 0.26f))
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
		SkyburnProtocolApplyPilotMaterials(MeshComp, bFemale, SuitColor);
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
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("ANIM mannequin missing; custom pilot meshes stay unused"));
	MeshComp->SetVisibility(false);
	Character->GetCapsuleComponent()->SetHiddenInGame(false);
	Character->GetCapsuleComponent()->SetVisibility(true);
	SkyburnProtocolHideExtraMeshes(Character);
}
