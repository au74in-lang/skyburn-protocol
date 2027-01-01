// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"
#include "Characters/Animation/SkyburnProtocolPilotAnimInstance.h"

ASkyburnProtocolCosmeticsVendor::ASkyburnProtocolCosmeticsVendor()
{
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(USkyburnProtocolPilotAnimInstance::StaticClass());
}

void ASkyburnProtocolCosmeticsVendor::BeginPlay()
{
	Super::BeginPlay();
	SkyburnProtocolApplyPilotMesh(this, false);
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
