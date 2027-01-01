// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/Interactable.h"
#include "DriftwakeCosmeticsVendor.generated.h"

UCLASS()
class DRIFTWAKE_API ADriftwakeCosmeticsVendor : public ACharacter, public IDriftwakeInteractable
{
	GENERATED_BODY()

public:
	ADriftwakeCosmeticsVendor();

	virtual void BeginPlay() override;
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
};
