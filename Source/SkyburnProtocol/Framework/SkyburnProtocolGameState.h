// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSkyburnProtocolEventBanner, const FText&, Message);

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ASkyburnProtocolGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetCurrentPlanet(ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	ESkyburnProtocolPlanet GetCurrentPlanet() const { return CurrentPlanet; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void BroadcastEvent(const FText& Message);

	void StartRaidClock();
	void TickRaidClock(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	float GetRaidTimeRemaining() const { return RaidTimeRemaining; }

	UPROPERTY(BlueprintAssignable, Category = "Skyburn Protocol")
	FSkyburnProtocolEventBanner OnEventBanner;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bCombatEnabled = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bSafeZone = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	float RaidTimeRemaining = 0.f;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_CurrentPlanet, BlueprintReadOnly, Category = "Skyburn Protocol")
	ESkyburnProtocolPlanet CurrentPlanet = ESkyburnProtocolPlanet::Haven;

	UPROPERTY(ReplicatedUsing = OnRep_LastEvent, BlueprintReadOnly, Category = "Skyburn Protocol")
	FText LastEvent;

	UFUNCTION()
	void OnRep_CurrentPlanet();

	UFUNCTION()
	void OnRep_LastEvent();
};
