// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"
#include "Characters/Animation/SkyburnProtocolPilotAnimInstance.h"

ASkyburnProtocolQuestNPC::ASkyburnProtocolQuestNPC()
{
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(USkyburnProtocolPilotAnimInstance::StaticClass());
	DisplayName = FText::FromString(TEXT("Mira Quill"));
}

void ASkyburnProtocolQuestNPC::BeginPlay()
{
	Super::BeginPlay();
	ApplyAppearance();
}

void ASkyburnProtocolQuestNPC::ApplyAppearance()
{
	const bool bFemale = NPCId != FName(TEXT("orrin"));
	SkyburnProtocolApplyPilotMesh(this, bFemale);
}

void ASkyburnProtocolQuestNPC::Interact(APawn* InstigatorPawn)
{
	if (!InstigatorPawn)
	{
		return;
	}
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController()))
	{
		PC->ShowQuestMenu(NPCId);
	}
}

FText ASkyburnProtocolQuestNPC::GetInteractPrompt() const
{
	return FText::FromString(FString::Printf(TEXT("Talk to %s"), *DisplayName.ToString()));
}
