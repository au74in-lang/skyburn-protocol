// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Core/DriftwakeTypes.h"
#include "HavenCasinoActor.generated.h"

class UStaticMeshComponent;

/** Staffed casino table. In-game currency only. */
UCLASS()
class DRIFTWAKE_API AHavenCasinoActor : public AActor, public IDriftwakeInteractable
{
	GENERATED_BODY()

public:
	AHavenCasinoActor();

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	EDriftwakeCasinoGame Game = EDriftwakeCasinoGame::Roulette;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetAmount = 10;

protected:
	void PlayRoulette(class ADriftwakePlayerState* PS);
	void PlaySlots(class ADriftwakePlayerState* PS);
	void PlayBlackjack(class ADriftwakePlayerState* PS);
	void PlayDice(class ADriftwakePlayerState* PS);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};
