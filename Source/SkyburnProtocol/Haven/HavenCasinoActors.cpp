// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenCasinoActors.h"
#include "Haven/HavenMeshUtil.h"
#include "Haven/HavenPlayerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AHavenCasinoDealerActor::AHavenCasinoDealerActor()
{
	StationKind = EHavenStationKind::CasinoDealer;
	PromptAction = FText::FromString(TEXT("Talk"));
}

void AHavenCasinoDealerActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.45f, 0.45f, 1.7f), FLinearColor(0.16f, 0.12f, 0.1f));
}

void AHavenCasinoDealerActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenCasinoTableActor::AHavenCasinoTableActor()
{
	StationKind = EHavenStationKind::CasinoTable;
}

void AHavenCasinoTableActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(1.4f, 1.4f, 0.35f), FLinearColor(0.08f, 0.14f, 0.1f));
}

void AHavenCasinoTableActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenSlotMachineActor::AHavenSlotMachineActor()
{
	StationKind = EHavenStationKind::SlotMachine;
	DisplayName = FText::FromString(TEXT("Slots"));
	PromptAction = FText::FromString(TEXT("Play slots"));
}

void AHavenSlotMachineActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.7f, 0.55f, 1.6f), FLinearColor(0.14f, 0.1f, 0.08f));
}

void AHavenSlotMachineActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->OpenSlotsMachine();
		}
	}
}

AHavenCosmeticsKioskActor::AHavenCosmeticsKioskActor()
{
	StationKind = EHavenStationKind::CosmeticsKiosk;
	DisplayName = FText::FromString(TEXT("Cosmetics"));
	PromptAction = FText::FromString(TEXT("Browse cosmetics"));
}

void AHavenCosmeticsKioskActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.7f, 0.5f, 1.4f), FLinearColor(0.18f, 0.16f, 0.14f));
}

void AHavenCosmeticsKioskActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenQuestTerminalActor::AHavenQuestTerminalActor()
{
	StationKind = EHavenStationKind::QuestTerminal;
	DisplayName = FText::FromString(TEXT("Haven Relay"));
	PromptAction = FText::FromString(TEXT("Use quest terminal"));
}

void AHavenQuestTerminalActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.55f, 0.35f, 1.5f), FLinearColor(0.08f, 0.1f, 0.12f));
}

void AHavenQuestTerminalActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenQuestGiverActor::AHavenQuestGiverActor()
{
	StationKind = EHavenStationKind::QuestGiver;
	DisplayName = FText::FromString(TEXT("Sera Holt"));
	PromptAction = FText::FromString(TEXT("Talk to Sera Holt"));
}

void AHavenQuestGiverActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.42f, 0.42f, 1.7f), FLinearColor(0.2f, 0.18f, 0.14f));
	SetActorHiddenInGame(!bEnabledNPC);
	SetActorEnableCollision(bEnabledNPC);
}

void AHavenQuestGiverActor::HandleInteract(APawn* InstigatorPawn)
{
	if (bEnabledNPC)
	{
		Super::HandleInteract(InstigatorPawn);
	}
}

AHavenMarketStallActor::AHavenMarketStallActor()
{
	StationKind = EHavenStationKind::MarketStall;
	PromptAction = FText::FromString(TEXT("Browse stall"));
}

void AHavenMarketStallActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(1.1f, 0.7f, 0.9f), FLinearColor(0.2f, 0.17f, 0.12f));
}

void AHavenMarketStallActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenSeatActor::AHavenSeatActor()
{
	StationKind = EHavenStationKind::Seat;
	PromptAction = FText::FromString(TEXT("Sit"));
}

void AHavenSeatActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.9f, 0.4f, 0.28f), FLinearColor(0.18f, 0.16f, 0.13f));
}

FText AHavenSeatActor::GetInteractPrompt() const
{
	return Occupant.IsValid() ? FText::FromString(TEXT("Stand")) : FText::FromString(TEXT("Sit"));
}

void AHavenSeatActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

void AHavenSeatActor::SetOccupiedBy(APawn* Pawn, bool bSit)
{
	if (!Pawn)
	{
		return;
	}
	if (bSit)
	{
		if (Occupant.IsValid() && Occupant.Get() != Pawn)
		{
			return;
		}
		SavedPawnTransform = Pawn->GetActorTransform();
		Occupant = Pawn;
		Pawn->SetActorLocation(GetActorLocation() + FVector(0.f, 0.f, 50.f));
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->DisableMovement();
			}
		}
		PromptAction = FText::FromString(TEXT("Stand"));
	}
	else if (Occupant.Get() == Pawn)
	{
		Pawn->SetActorTransform(SavedPawnTransform);
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->SetMovementMode(MOVE_Walking);
			}
		}
		Occupant.Reset();
		PromptAction = FText::FromString(TEXT("Sit"));
	}
}
