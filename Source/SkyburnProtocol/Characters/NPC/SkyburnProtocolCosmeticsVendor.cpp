// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"

ASkyburnProtocolCosmeticsVendor::ASkyburnProtocolCosmeticsVendor()
{
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
}

void ASkyburnProtocolCosmeticsVendor::BeginPlay()
{
	Super::BeginPlay();
	SkyburnProtocolApplyPilotMesh(this, false, FLinearColor(0.36f, 0.22f, 0.16f));
	SkyburnProtocolAttachNameLabel(this, TEXT("Cosmetics"));
}

void ASkyburnProtocolCosmeticsVendor::Interact(APawn* InstigatorPawn)
{
	if (!InstigatorPawn)
	{
		return;
	}
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController()))
	{
		PC->ShowCosmeticsMenu();
	}
}

FText ASkyburnProtocolCosmeticsVendor::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Browse cosmetics"));
}
