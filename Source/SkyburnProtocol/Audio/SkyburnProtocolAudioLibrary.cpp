// Copyright Skyburn Protocol. All Rights Reserved.

#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"

FString USkyburnProtocolAudioLibrary::SoundPathFor(ESkyburnProtocolAudioEvent Event, ESkyburnProtocolProgressionTier Tier, int32 Variation)
{
	const TCHAR* EventName = TEXT("Interact");
	switch (Event)
	{
	case ESkyburnProtocolAudioEvent::Footstep: EventName = TEXT("Footstep"); break;
	case ESkyburnProtocolAudioEvent::Jump: EventName = TEXT("Jump"); break;
	case ESkyburnProtocolAudioEvent::Land: EventName = TEXT("Land"); break;
	case ESkyburnProtocolAudioEvent::Vault: EventName = TEXT("Vault"); break;
	case ESkyburnProtocolAudioEvent::Fire: EventName = TEXT("Fire"); break;
	case ESkyburnProtocolAudioEvent::Hit: EventName = TEXT("Hit"); break;
	case ESkyburnProtocolAudioEvent::Reload: EventName = TEXT("Reload"); break;
	case ESkyburnProtocolAudioEvent::ShipEngine: EventName = TEXT("ShipEngine"); break;
	case ESkyburnProtocolAudioEvent::VaultHack: EventName = TEXT("VaultHack"); break;
	case ESkyburnProtocolAudioEvent::Extract: EventName = TEXT("Extract"); break;
	default: break;
	}

	const int32 TierIndex = static_cast<int32>(Tier);
	return FString::Printf(TEXT("/Game/Audio/MS_%s_T%d_V%d.MS_%s_T%d_V%d"), EventName, TierIndex, Variation, EventName, TierIndex, Variation);
}

void USkyburnProtocolAudioLibrary::PlayEvent(UObject* WorldContext, ESkyburnProtocolAudioEvent Event, const FVector& Location, ESkyburnProtocolProgressionTier Tier)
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
	USoundBase* Sound = Cast<USoundBase>(StaticLoadObject(USoundBase::StaticClass(), nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet));
	if (!Sound)
	{
		const FString Fallback = SoundPathFor(Event, Tier, 1);
		Sound = Cast<USoundBase>(StaticLoadObject(USoundBase::StaticClass(), nullptr, *Fallback, nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
	if (!Sound)
	{
		return;
	}

	USoundAttenuation* Attenuation = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/Audio/ATT_World.ATT_World"));
	UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, 1.f, 1.f, 0.f, Attenuation);
}
