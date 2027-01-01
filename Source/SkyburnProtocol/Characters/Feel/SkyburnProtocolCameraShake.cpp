// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Feel/SkyburnProtocolCameraShake.h"

void USkyburnProtocolCameraShake::Start(float DamageScale)
{
	const float Scale = FMath::Clamp(DamageScale, 0.25f, 2.5f);
	Amplitude = 0.35f * Scale;
	TimeRemaining = 0.12f + 0.04f * Scale;
	Elapsed = 0.f;
}

FRotator USkyburnProtocolCameraShake::TickShake(float DeltaSeconds)
{
	if (TimeRemaining <= 0.f)
	{
		return FRotator::ZeroRotator;
	}

	Elapsed += DeltaSeconds;
	TimeRemaining -= DeltaSeconds;
	const float Dampen = FMath::Clamp(TimeRemaining / 0.16f, 0.f, 1.f);
	const float Pitch = FMath::Sin(Elapsed * Frequency) * Amplitude * Dampen;
	const float Yaw = FMath::Cos(Elapsed * Frequency * 0.7f) * Amplitude * 0.45f * Dampen;
	return FRotator(Pitch, Yaw, 0.f);
}
