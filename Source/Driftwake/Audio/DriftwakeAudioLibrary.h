// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeAudioLibrary.generated.h"

class USoundBase;
class USoundAttenuation;

UENUM(BlueprintType)
enum class EDriftwakeAudioEvent : uint8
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
class DRIFTWAKE_API UDriftwakeAudioLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Plays a spatial, attenuated one-shot. Picks a variation from the loaded set when assets exist. */
	UFUNCTION(BlueprintCallable, Category = "Driftwake|Audio", meta = (WorldContext = "WorldContext"))
	static void PlayEvent(UObject* WorldContext, EDriftwakeAudioEvent Event, const FVector& Location, EDriftwakeProgressionTier Tier = EDriftwakeProgressionTier::Common);

	static FString SoundPathFor(EDriftwakeAudioEvent Event, EDriftwakeProgressionTier Tier, int32 Variation);
};
