// Copyright Driftwake. All Rights Reserved.

#include "Characters/NPC/DriftwakeCosmeticsVendor.h"
#include "Framework/DriftwakePlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/DriftwakeTypes.h"
#include "Engine/SkeletalMesh.h"

ADriftwakeCosmeticsVendor::ADriftwakeCosmeticsVendor()
{
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(DriftwakeConstants::CharacterCapsuleRadius, DriftwakeConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -DriftwakeConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
}

void ADriftwakeCosmeticsVendor::BeginPlay()
{
	Super::BeginPlay();
	USkeletalMesh* Mannequin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (Mannequin)
	{
		GetMesh()->SetSkeletalMesh(Mannequin);
	}
}

void ADriftwakeCosmeticsVendor::Interact(APawn* InstigatorPawn)
{
	if (!InstigatorPawn)
	{
		return;
	}
	if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(InstigatorPawn->GetController()))
	{
		PC->ShowCosmeticsMenu();
	}
}

FText ADriftwakeCosmeticsVendor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Browse cosmetics"));
}
