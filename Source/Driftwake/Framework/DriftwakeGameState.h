// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDriftwakeEventBanner, const FText&, Message);

UCLASS()
class DRIFTWAKE_API ADriftwakeGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ADriftwakeGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetCurrentPlanet(EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	EDriftwakePlanet GetCurrentPlanet() const { return CurrentPlanet; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void BroadcastEvent(const FText& Message);

	void StartRaidClock();
	void TickRaidClock(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	float GetRaidTimeRemaining() const { return RaidTimeRemaining; }

	UPROPERTY(BlueprintAssignable, Category = "Driftwake")
	FDriftwakeEventBanner OnEventBanner;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bCombatEnabled = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bSafeZone = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	float RaidTimeRemaining = 0.f;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_CurrentPlanet, BlueprintReadOnly, Category = "Driftwake")
	EDriftwakePlanet CurrentPlanet = EDriftwakePlanet::Haven;

	UPROPERTY(ReplicatedUsing = OnRep_LastEvent, BlueprintReadOnly, Category = "Driftwake")
	FText LastEvent;

	UFUNCTION()
	void OnRep_CurrentPlanet();

	UFUNCTION()
	void OnRep_LastEvent();
};
