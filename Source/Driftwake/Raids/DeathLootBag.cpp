// Copyright Driftwake. All Rights Reserved.

#include "Raids/DeathLootBag.h"
#include "Core/DriftwakeTypes.h"
#include "TimerManager.h"

ADeathLootBag::ADeathLootBag()
{
	DespawnSeconds = DriftwakeConstants::LootBagDespawnSeconds;
}

void ADeathLootBag::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(DespawnTimer, this, &ADeathLootBag::DespawnBag, DespawnSeconds, false);
	}
}

void ADeathLootBag::DespawnBag()
{
	Destroy();
}
