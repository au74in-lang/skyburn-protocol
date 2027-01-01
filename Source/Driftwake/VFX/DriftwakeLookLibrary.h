// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VFX/DriftwakeLookTypes.h"
#include "DriftwakeLookLibrary.generated.h"

class APostProcessVolume;
class UTexture;
struct FPostProcessSettings;

UCLASS()
class DRIFTWAKE_API UDriftwakeLookLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look")
	static FDriftwakePlanetLook GetPlanetLook(EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look")
	static EDriftwakePlanet PlanetFromWorld(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look", meta = (WorldContext = "WorldContext"))
	static APostProcessVolume* ApplyPlanetLook(UObject* WorldContext, EDriftwakePlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look")
	static void ApplyQualityPreset(EDriftwakeQualityPreset Preset);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look")
	static EDriftwakeQualityPreset DetectQualityPreset();

	static void FillPostProcessSettings(FPostProcessSettings& Settings, const FDriftwakePlanetLook& Look, UTexture* Lut);
	static FString QualityPresetName(EDriftwakeQualityPreset Preset);
};
