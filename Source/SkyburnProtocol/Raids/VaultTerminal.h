// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "VaultTerminal.generated.h"

class UStaticMeshComponent;

/**
 * Vault terminal hack: 3.4 s hold progress, then loot.
 * Starting the hack trips an alarm with a visible countdown.
 * Reinforcements arrive after 8 s, ideally by dropship.
 */
UCLASS()
class SKYBURNPROTOCOL_API AVaultTerminal : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AVaultTerminal();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UFUNCTION(BlueprintCallable, Category = "Vault")
	void CancelHack(APawn* InstigatorPawn);

	UFUNCTION(BlueprintCallable, Category = "Vault")
	float GetHackProgress() const { return HackProgress; }

	UFUNCTION(BlueprintCallable, Category = "Vault")
	bool IsHacking() const { return bHacking; }

	UFUNCTION(BlueprintCallable, Category = "Vault")
	bool IsAlarmActive() const { return bAlarmActive; }

	UFUNCTION(BlueprintCallable, Category = "Vault")
	float GetCountdownRemaining() const { return CountdownRemaining; }

protected:
	void BeginAlarm();
	void CompleteHack();
	void SpawnDropship();
	void FinishCountdown();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vault")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	float HackProgress = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	bool bHacking = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	bool bAlarmActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	bool bLootReleased = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	bool bReinforcementsSent = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Vault")
	float CountdownRemaining = 0.f;

	UPROPERTY()
	TWeakObjectPtr<APawn> CurrentHacker;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float HackSeconds = 3.4f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float AlarmCountdownSeconds = 8.f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	int32 ReinforcementCount = 3;
};
