// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HavenSafeZoneSubsystem.generated.h"

/**
 * Haven has no combat. Gameplay disables weapons when bCombatEnabled is false.
 * This subsystem restores vitals if anything still applies damage in the safe zone.
 */
UCLASS()
class SKYBURNPROTOCOL_API UHavenSafeZoneSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
};
