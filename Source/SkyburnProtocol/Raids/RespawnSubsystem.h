// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/SkyburnProtocolTypes.h"
#include "RespawnSubsystem.generated.h"

class APlayerController;

USTRUCT()
struct FSkyburnProtocolRespawnState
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
class SKYBURNPROTOCOL_API URespawnSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void NotifyDied(APlayerController* Controller);
	void NotifyKill(APlayerController* Controller);
	void NotifyExtracted(APlayerController* Controller);
	void ConfirmRespawn(APlayerController* Controller, ESkyburnProtocolRespawnChoice Choice);

	float GetRemainingSeconds(APlayerController* Controller) const;
	bool IsWaiting(APlayerController* Controller) const;

protected:
	FSkyburnProtocolRespawnState* FindState(APlayerController* Controller);
	const FSkyburnProtocolRespawnState* FindState(APlayerController* Controller) const;
	void ResetDeathCount(APlayerController* Controller);
	void FinishRespawn(APlayerController* Controller, ESkyburnProtocolRespawnChoice Choice);
	ESkyburnProtocolPlanet GetCurrentPlanet() const;

	UPROPERTY()
	TArray<FSkyburnProtocolRespawnState> States;
};
