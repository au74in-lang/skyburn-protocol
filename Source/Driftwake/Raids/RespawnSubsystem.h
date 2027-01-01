// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/DriftwakeTypes.h"
#include "RespawnSubsystem.generated.h"

class APlayerController;

USTRUCT()
struct FDriftwakeRespawnState
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<APlayerController> Controller;

	int32 DeathCount = 0;
	float RespawnReadyTime = 0.f;
	float LastDeathTime = -10000.f;
	bool bWaiting = false;
};

/**
 * Respawn timer: 15 s plus 10 s per death.
 * Choice is available during the countdown. Respawn enables at zero.
 * Resets after a kill, 5 minutes without dying, or extracting.
 * Homeowners choose Haven or their house. Non-owners go to Haven.
 */
UCLASS()
class DRIFTWAKE_API URespawnSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void NotifyDied(APlayerController* Controller);
	void NotifyKill(APlayerController* Controller);
	void NotifyExtracted(APlayerController* Controller);
	void ConfirmRespawn(APlayerController* Controller, EDriftwakeRespawnChoice Choice);

	float GetRemainingSeconds(APlayerController* Controller) const;
	bool IsWaiting(APlayerController* Controller) const;

protected:
	FDriftwakeRespawnState* FindState(APlayerController* Controller);
	const FDriftwakeRespawnState* FindState(APlayerController* Controller) const;
	void ResetDeathCount(APlayerController* Controller);
	void FinishRespawn(APlayerController* Controller, EDriftwakeRespawnChoice Choice);
	EDriftwakePlanet GetCurrentPlanet() const;

	UPROPERTY()
	TArray<FDriftwakeRespawnState> States;
};
