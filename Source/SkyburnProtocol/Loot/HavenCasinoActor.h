// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenCasinoActor.generated.h"

class UStaticMeshComponent;

/** Staffed casino table. In-game currency only. */
UCLASS()
class SKYBURNPROTOCOL_API AHavenCasinoActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHavenCasinoActor();

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Roulette;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 BetAmount = 10;

protected:
	void PlayRoulette(class ASkyburnProtocolPlayerState* PS);
	void PlaySlots(class ASkyburnProtocolPlayerState* PS);
	void PlayBlackjack(class ASkyburnProtocolPlayerState* PS);
	void PlayDice(class ASkyburnProtocolPlayerState* PS);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};
