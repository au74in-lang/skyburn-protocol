// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SupplyDropActor.generated.h"

class UStaticMeshComponent;

/** Falls from the sky, then becomes a neutral loot crate. */
UCLASS()
class SKYBURNPROTOCOL_API ASupplyDropActor : public AActor
{
	GENERATED_BODY()

public:
	ASupplyDropActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void BeginDrop(const FVector& LandLocation, bool bRich);

protected:
	void Land();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Raid")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Replicated)
	FVector LandLocation = FVector::ZeroVector;

	UPROPERTY(Replicated)
	bool bRichDrop = false;

	UPROPERTY(Replicated)
	bool bLanded = false;
};
