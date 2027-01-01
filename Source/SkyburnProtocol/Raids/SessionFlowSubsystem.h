// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SessionFlowSubsystem.generated.h"

class APlayerController;

/**
 * Applies SaveGame state after login and enforces raid equal-start on Ashwake.
 * Star map travel, loading, and persistence stay server-authoritative.
 */
UCLASS()
class SKYBURNPROTOCOL_API USessionFlowSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	void ApplyForController(APlayerController* Controller);

	TSet<uint32> AppliedPlayers;
};
