// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeRaidStateActor.generated.h"

/** Replicated Homestead raid flag so clients can warn that a home is under attack. */
UCLASS()
class SKYBURNPROTOCOL_API AHomeRaidStateActor : public AActor
{
	GENERATED_BODY()

public:
	AHomeRaidStateActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetUnderAttack(bool bInUnderAttack);
	void SetDefenseLevel(int32 InDefenseLevel);

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	bool IsUnderAttack() const { return bUnderAttack; }

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	int32 GetDefenseLevel() const { return DefenseLevel; }

protected:
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Homestead")
	bool bUnderAttack = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Homestead")
	int32 DefenseLevel = 0;
};
