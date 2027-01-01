// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Loot/DriftwakeLootTypes.h"
#include "DriftwakeLootLibrary.generated.h"

class ALootContainer;
class APawn;
class UInventoryComponent;
class ADriftwakePlayerState;

UCLASS()
class DRIFTWAKE_API UDriftwakeLootLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static EDriftwakeRaidRarity RollRaidRarity(const UObject* WorldContext, EDriftwakeLootContainerType ContainerType);

	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static TArray<FDriftwakeItemStack> RollContainerLoot(const UObject* WorldContext, EDriftwakeLootContainerType ContainerType);

	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static ALootContainer* SpawnContainer(UObject* WorldContext, EDriftwakeLootContainerType ContainerType, const FVector& Location, const FRotator& Rotation);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static UInventoryComponent* GetPawnInventory(APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static ADriftwakePlayerState* GetDriftwakePlayerState(APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static bool IsWithinInteractRange(const AActor* Actor, const APawn* Pawn, float Range = 320.f);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static FLinearColor NeutralContainerColor();

	static const FDriftwakeItemRow* FindItemRow(const UObject* WorldContext, FName ItemId);
	static int32 GetMaxStack(const UObject* WorldContext, FName ItemId);
};
