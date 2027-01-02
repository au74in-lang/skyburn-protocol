// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/DeathLootBag.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"

ADeathLootBag::ADeathLootBag()
{
	DespawnSeconds = SkyburnProtocolConstants::LootBagDespawnSeconds;
}

void ADeathLootBag::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADeathLootBag, RaidInstanceId);
}

void ADeathLootBag::BeginPlay()
{
	Super::BeginPlay();

	// Keep the dropped inventory, but never render the placeholder cube through the body.
	if (Mesh)
	{
		Mesh->SetVisibility(false, true);
		Mesh->SetHiddenInGame(true, true);
		Mesh->SetCastShadow(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}

	if (HasAuthority())
	{
		if (URaidInstanceSubsystem* Raid = GetWorld() ? GetWorld()->GetSubsystem<URaidInstanceSubsystem>() : nullptr)
		{
			RaidInstanceId = Raid->GetInstanceId();
		}
		GetWorldTimerManager().SetTimer(DespawnTimer, this, &ADeathLootBag::DespawnBag, DespawnSeconds, false);
	}
}

bool ADeathLootBag::IsLooterStillInRaid(const APawn* InstigatorPawn) const
{
	if (!InstigatorPawn)
	{
		return false;
	}

	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(InstigatorPawn))
	{
		if (Character->IsDead())
		{
			return false;
		}
	}

	const APlayerController* PC = Cast<APlayerController>(InstigatorPawn->GetController());
	if (!PC)
	{
		return false;
	}

	if (const URaidInstanceSubsystem* Raid = GetWorld() ? GetWorld()->GetSubsystem<URaidInstanceSubsystem>() : nullptr)
	{
		if (Raid->IsPlayerLockedOut(PC))
		{
			return false;
		}
		if (RaidInstanceId != 0 && Raid->GetInstanceId() != 0 && Raid->GetInstanceId() != RaidInstanceId)
		{
			return false;
		}
	}

	return true;
}

bool ADeathLootBag::CanInteract(const APawn* InstigatorPawn) const
{
	return Super::CanInteract(InstigatorPawn) && IsLooterStillInRaid(InstigatorPawn);
}

void ADeathLootBag::Interact(APawn* InstigatorPawn)
{
	if (!IsLooterStillInRaid(InstigatorPawn))
	{
		return;
	}
	Super::Interact(InstigatorPawn);
}

void ADeathLootBag::DespawnBag()
{
	Destroy();
}
