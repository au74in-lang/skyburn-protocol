// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SkyburnProtocolFXLibrary.generated.h"

UENUM(BlueprintType)
enum class ESkyburnProtocolFX : uint8
{
	Muzzle,
	Dust,
	Sparks,
	Smoke,
	EngineExhaust
};

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolFXLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|FX", meta = (WorldContext = "WorldContext"))
	static void SpawnFX(UObject* WorldContext, ESkyburnProtocolFX FX, const FVector& Location, const FRotator& Rotation);

	/** Extra look FX. Missing Niagara systems stay silent. Does not change the ESkyburnProtocolFX contract. */
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|FX", meta = (WorldContext = "WorldContext"))
	static void SpawnNamedFX(UObject* WorldContext, FName FXName, const FVector& Location, const FRotator& Rotation);

	static FString SystemPathFor(ESkyburnProtocolFX FX);
	static FString NamedSystemPathFor(FName FXName);
};
