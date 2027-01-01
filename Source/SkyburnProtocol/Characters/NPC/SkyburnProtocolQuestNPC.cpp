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
	const bool bOrrin = NPCId == FName(TEXT("orrin"));
	if (bOrrin)
	{
		DisplayName = FText::FromString(TEXT("Orrin Bell"));
	}
	else
	{
		DisplayName = FText::FromString(TEXT("Mira Quill"));
	}
	const FLinearColor Suit = bOrrin ? FLinearColor(0.42f, 0.43f, 0.45f) : FLinearColor(0.12f, 0.20f, 0.42f);
	SkyburnProtocolApplyPilotMesh(this, !bOrrin, Suit);
	SkyburnProtocolAttachNameLabel(this, DisplayName.ToString(), bOrrin ? 90.f : 72.f);
	UE_LOG(LogTemp, Log, TEXT("HUB label=%s id=%s"), *DisplayName.ToString(), *NPCId.ToString());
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
