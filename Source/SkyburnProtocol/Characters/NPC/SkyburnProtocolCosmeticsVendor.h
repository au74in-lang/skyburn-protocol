// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/Interactable.h"
#include "SkyburnProtocolCosmeticsVendor.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolCosmeticsVendor : public ACharacter, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	ASkyburnProtocolCosmeticsVendor();

	virtual void BeginPlay() override;
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
};
