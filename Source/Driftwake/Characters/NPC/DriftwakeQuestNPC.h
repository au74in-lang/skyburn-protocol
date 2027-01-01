// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/Interactable.h"
#include "DriftwakeQuestNPC.generated.h"

UCLASS()
class DRIFTWAKE_API ADriftwakeQuestNPC : public ACharacter, public IDriftwakeInteractable
{
	GENERATED_BODY()

public:
	ADriftwakeQuestNPC();

	virtual void BeginPlay() override;
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UFUNCTION(BlueprintCallable, Category = "Quest")
	FName GetNPCId() const { return NPCId; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName NPCId = TEXT("mira");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText DisplayName;
};
