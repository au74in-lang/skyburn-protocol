// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "UObject/UObjectGlobals.h"

inline USkeletalMesh* SkyburnProtocolLoadPilotMesh(bool bFemale)
{
	const TCHAR* Primary = bFemale
		? TEXT("/Game/Models/Characters/SKM_PilotFemale.SKM_PilotFemale")
		: TEXT("/Game/Models/Characters/SKM_PilotMale.SKM_PilotMale");
	const TCHAR* Secondary = bFemale
		? TEXT("/Game/Models/Characters/SKM_PilotMale.SKM_PilotMale")
		: TEXT("/Game/Models/Characters/SKM_PilotFemale.SKM_PilotFemale");

	if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(StaticLoadObject(USkeletalMesh::StaticClass(), nullptr, Primary, nullptr, LOAD_NoWarn | LOAD_Quiet)))
	{
		return Mesh;
	}
	return Cast<USkeletalMesh>(StaticLoadObject(USkeletalMesh::StaticClass(), nullptr, Secondary, nullptr, LOAD_NoWarn | LOAD_Quiet));
}

inline void SkyburnProtocolApplyPilotMesh(ACharacter* Character, bool bFemale)
{
	if (!Character || !Character->GetMesh() || !Character->GetCapsuleComponent())
	{
		return;
	}

	if (USkeletalMesh* Pilot = SkyburnProtocolLoadPilotMesh(bFemale))
	{
		Character->GetMesh()->SetSkeletalMesh(Pilot);
		Character->GetMesh()->SetVisibility(true);
		Character->GetCapsuleComponent()->SetHiddenInGame(true);
		return;
	}

	Character->GetMesh()->SetVisibility(false);
	Character->GetCapsuleComponent()->SetHiddenInGame(false);
	Character->GetCapsuleComponent()->SetVisibility(true);
}
