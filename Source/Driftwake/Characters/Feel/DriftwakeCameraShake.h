// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DriftwakeCameraShake.generated.h"

/** Lightweight camera kick. Scale grows with weapon damage. */
UCLASS()
class DRIFTWAKE_API UDriftwakeCameraShake : public UObject
{
	GENERATED_BODY()

public:
	void Start(float DamageScale);
	FRotator TickShake(float DeltaSeconds);
	bool IsActive() const { return TimeRemaining > 0.f; }

private:
	float TimeRemaining = 0.f;
	float Amplitude = 0.f;
	float Frequency = 22.f;
	float Elapsed = 0.f;
};
