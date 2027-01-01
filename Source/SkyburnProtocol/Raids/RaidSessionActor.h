// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RaidSessionActor.generated.h"

/** Replicated Ashwake instance identity, loot seed, and raid clock. */
UCLASS()
class SKYBURNPROTOCOL_API ARaidSessionActor : public AActor
{
	GENERATED_BODY()

public:
	ARaidSessionActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	void StartInstance(int32 InInstanceId, int32 InLootSeed, float InClockSeconds);

	UFUNCTION(BlueprintCallable, Category = "Raid")
	int32 GetInstanceId() const { return InstanceId; }

	UFUNCTION(BlueprintCallable, Category = "Raid")
	int32 GetLootSeed() const { return LootSeed; }

	UFUNCTION(BlueprintCallable, Category = "Raid")
	float GetClockRemaining() const { return ClockRemaining; }

	UFUNCTION(BlueprintCallable, Category = "Raid")
	bool IsClosed() const { return bClosed; }

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raid")
	int32 InstanceId = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raid")
	int32 LootSeed = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raid")
	float ClockRemaining = 360.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raid")
	bool bClosed = false;
};
