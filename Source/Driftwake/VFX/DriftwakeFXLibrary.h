// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DriftwakeFXLibrary.generated.h"

UENUM(BlueprintType)
enum class EDriftwakeFX : uint8
{
	Muzzle,
	Dust,
	Sparks,
	Smoke,
	EngineExhaust
};

UCLASS()
class DRIFTWAKE_API UDriftwakeFXLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Driftwake|FX", meta = (WorldContext = "WorldContext"))
	static void SpawnFX(UObject* WorldContext, EDriftwakeFX FX, const FVector& Location, const FRotator& Rotation);

	/** Extra look FX. Missing Niagara systems stay silent. Does not change the EDriftwakeFX contract. */
	UFUNCTION(BlueprintCallable, Category = "Driftwake|FX", meta = (WorldContext = "WorldContext"))
	static void SpawnNamedFX(UObject* WorldContext, FName FXName, const FVector& Location, const FRotator& Rotation);

	static FString SystemPathFor(EDriftwakeFX FX);
	static FString NamedSystemPathFor(FName FXName);
};
