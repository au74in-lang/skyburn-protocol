// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Loot/Inventory/LootContainer.h"
#include "DeathLootBag.generated.h"

/** Dropped on death. Despawns after about 5 minutes. */
UCLASS()
class DRIFTWAKE_API ADeathLootBag : public ALootContainer
{
	GENERATED_BODY()

public:
	ADeathLootBag();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float DespawnSeconds = 300.f;

protected:
	FTimerHandle DespawnTimer;

	UFUNCTION()
	void DespawnBag();
};
