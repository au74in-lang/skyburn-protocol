// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"

ASkyburnProtocolQuestNPC::ASkyburnProtocolQuestNPC()
{
	bReplicates = true;
	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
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
	const FLinearColor Suit = bFemale ? FLinearColor(0.08f, 0.14f, 0.28f) : FLinearColor(0.28f, 0.29f, 0.30f);
	SkyburnProtocolApplyPilotMesh(this, bFemale, Suit);
	SkyburnProtocolAttachNameLabel(this, DisplayName.ToString());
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
