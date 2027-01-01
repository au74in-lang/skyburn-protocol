// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "HomeRaidBeacon.generated.h"

class UStaticMeshComponent;

/** Homestead interactable that starts a home raid. Loot/Economy still owns plot defenses. */
UCLASS()
class DRIFTWAKE_API AHomeRaidBeacon : public AActor, public IDriftwakeInteractable
{
	GENERATED_BODY()

public:
	AHomeRaidBeacon();

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Homestead")
	TObjectPtr<UStaticMeshComponent> Mesh;
};
