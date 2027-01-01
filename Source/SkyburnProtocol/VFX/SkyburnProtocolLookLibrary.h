// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VFX/SkyburnProtocolLookTypes.h"
#include "SkyburnProtocolLookLibrary.generated.h"

class APostProcessVolume;
class UTexture;
struct FPostProcessSettings;

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolLookLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look")
	static FSkyburnProtocolPlanetLook GetPlanetLook(ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look")
	static ESkyburnProtocolPlanet PlanetFromWorld(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look", meta = (WorldContext = "WorldContext"))
	static APostProcessVolume* ApplyPlanetLook(UObject* WorldContext, ESkyburnProtocolPlanet Planet);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look")
	static void ApplyQualityPreset(ESkyburnProtocolQualityPreset Preset);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look")
	static ESkyburnProtocolQualityPreset DetectQualityPreset();

	static void FillPostProcessSettings(FPostProcessSettings& Settings, const FSkyburnProtocolPlanetLook& Look, UTexture* Lut);
	static FString QualityPresetName(ESkyburnProtocolQualityPreset Preset);
};
