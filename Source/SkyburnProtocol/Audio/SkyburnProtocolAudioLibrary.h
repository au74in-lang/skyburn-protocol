// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolAudioLibrary.generated.h"

class USoundBase;
class USoundAttenuation;

UENUM(BlueprintType)
enum class ESkyburnProtocolAudioEvent : uint8
{
	Footstep,
	Jump,
	Land,
	Vault,
	Fire,
	Hit,
	Reload,
	Interact,
	ShipEngine,
	VaultHack,
	Extract
};

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolAudioLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Plays a spatial, attenuated one-shot. Picks a variation from the loaded set when assets exist. */
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Audio", meta = (WorldContext = "WorldContext"))
	static void PlayEvent(UObject* WorldContext, ESkyburnProtocolAudioEvent Event, const FVector& Location, ESkyburnProtocolProgressionTier Tier = ESkyburnProtocolProgressionTier::Common);

	static FString SoundPathFor(ESkyburnProtocolAudioEvent Event, ESkyburnProtocolProgressionTier Tier, int32 Variation);
};
