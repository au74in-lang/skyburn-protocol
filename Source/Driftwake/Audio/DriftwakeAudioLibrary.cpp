// Copyright Driftwake. All Rights Reserved.

#include "Audio/DriftwakeAudioLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/World.h"

FString UDriftwakeAudioLibrary::SoundPathFor(EDriftwakeAudioEvent Event, EDriftwakeProgressionTier Tier, int32 Variation)
{
	const TCHAR* EventName = TEXT("Interact");
	switch (Event)
	{
	case EDriftwakeAudioEvent::Footstep: EventName = TEXT("Footstep"); break;
	case EDriftwakeAudioEvent::Jump: EventName = TEXT("Jump"); break;
	case EDriftwakeAudioEvent::Land: EventName = TEXT("Land"); break;
	case EDriftwakeAudioEvent::Vault: EventName = TEXT("Vault"); break;
	case EDriftwakeAudioEvent::Fire: EventName = TEXT("Fire"); break;
	case EDriftwakeAudioEvent::Hit: EventName = TEXT("Hit"); break;
	case EDriftwakeAudioEvent::Reload: EventName = TEXT("Reload"); break;
	case EDriftwakeAudioEvent::ShipEngine: EventName = TEXT("ShipEngine"); break;
	case EDriftwakeAudioEvent::VaultHack: EventName = TEXT("VaultHack"); break;
	case EDriftwakeAudioEvent::Extract: EventName = TEXT("Extract"); break;
	default: break;
	}

	const int32 TierIndex = static_cast<int32>(Tier);
	return FString::Printf(TEXT("/Game/Audio/MS_%s_T%d_V%d.MS_%s_T%d_V%d"), EventName, TierIndex, Variation, EventName, TierIndex, Variation);
}

void UDriftwakeAudioLibrary::PlayEvent(UObject* WorldContext, EDriftwakeAudioEvent Event, const FVector& Location, EDriftwakeProgressionTier Tier)
{
	if (!WorldContext)
	{
		return;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return;
	}

	const int32 Variation = FMath::RandRange(1, 3);
	const FString Path = SoundPathFor(Event, Tier, Variation);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path);
	if (!Sound)
	{
		return;
	}

	USoundAttenuation* Attenuation = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/Audio/ATT_World.ATT_World"));
	UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, 1.f, 1.f, 0.f, Attenuation);
}
