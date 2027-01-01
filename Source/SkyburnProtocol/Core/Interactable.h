// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class USkyburnProtocolInteractable : public UInterface
{
	GENERATED_BODY()
};

class SKYBURNPROTOCOL_API ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	virtual void Interact(APawn* InstigatorPawn) = 0;
	virtual FText GetInteractPrompt() const = 0;
	virtual bool CanInteract(const APawn* InstigatorPawn) const { return InstigatorPawn != nullptr; }
};
