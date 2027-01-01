// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "VaultTerminal.generated.h"

class UStaticMeshComponent;

/**
 * Vault terminal hack: hold progress, then alarm, countdown, and reinforcements.
 */
UCLASS()
class DRIFTWAKE_API AVaultTerminal : public AActor, public IDriftwakeInteractable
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
	float GetHackProgress() const { return HackProgress; }

	UFUNCTION(BlueprintCallable, Category = "Vault")
	bool IsAlarmActive() const { return bAlarmActive; }

	UFUNCTION(BlueprintCallable, Category = "Vault")
	float GetCountdownRemaining() const { return CountdownRemaining; }

protected:
	void CompleteHack();
	void SpawnReinforcements();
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
	float CountdownRemaining = 0.f;

	UPROPERTY()
	TWeakObjectPtr<APawn> CurrentHacker;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float HackSeconds = 8.f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float AlarmCountdownSeconds = 45.f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	int32 ReinforcementCount = 3;
};
