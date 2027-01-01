// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/Interactable.h"
#include "SkyburnProtocolQuestNPC.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolQuestNPC : public ACharacter, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	ASkyburnProtocolQuestNPC();

	virtual void BeginPlay() override;
	virtual void Interact(APawn* InstigatorPawn) override;
	void ApplyAppearance();
	virtual FText GetInteractPrompt() const override;

	UFUNCTION(BlueprintCallable, Category = "Quest")
	FName GetNPCId() const { return NPCId; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName NPCId = TEXT("mira");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText DisplayName;
};
