// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DropshipActor.generated.h"

class UStaticMeshComponent;

/** Reinforcement dropship. Flies in after the vault alarm countdown and unloads raiders. */
UCLASS()
class SKYBURNPROTOCOL_API ADropshipActor : public AActor
{
	GENERATED_BODY()

public:
	ADropshipActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void BeginRun(const FVector& TargetLocation, int32 InRaiderCount);

protected:
	void UnloadRaiders();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Raid")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Replicated)
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(Replicated)
	int32 RaiderCount = 3;

	UPROPERTY(Replicated)
	bool bUnloaded = false;

	float FlightTime = 0.f;
	FVector StartLocation = FVector::ZeroVector;
};
