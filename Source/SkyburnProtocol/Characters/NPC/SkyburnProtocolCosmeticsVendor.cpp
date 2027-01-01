// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Loot/SkyburnProtocolLootTypes.h"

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
	SkyburnProtocolApplyPilotMesh(this, false, FLinearColor(0.38f, 0.10f, 0.14f));
	FString VendorName = TEXT("Cosmetics Vendor");
	if (USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this))
	{
		for (const FSkyburnProtocolCosmeticRow& Row : Catalog->GetCosmetics())
		{
			if (Row.CosmeticId.ToString().Contains(TEXT("vendor")) && !Row.DisplayName.IsEmpty())
			{
				VendorName = Row.DisplayName.ToString();
				break;
			}
		}
	}
	SkyburnProtocolAttachNameLabel(this, VendorName);
	UE_LOG(LogTemp, Log, TEXT("HUB label=%s id=vendor"), *VendorName);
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
