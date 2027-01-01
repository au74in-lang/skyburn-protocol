// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Loot/Inventory/LootContainer.h"
#include "DeathLootBag.generated.h"

/** Dropped on death. Despawns after 330 seconds. Only players still in this raid can loot it. */
UCLASS()
class SKYBURNPROTOCOL_API ADeathLootBag : public ALootContainer
{
	GENERATED_BODY()

public:
	ADeathLootBag();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;
	virtual void Interact(APawn* InstigatorPawn) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	float DespawnSeconds = 330.f;

protected:
	bool IsLooterStillInRaid(const APawn* InstigatorPawn) const;

	FTimerHandle DespawnTimer;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Loot")
	int32 RaidInstanceId = 0;

	UFUNCTION()
	void DespawnBag();
};
