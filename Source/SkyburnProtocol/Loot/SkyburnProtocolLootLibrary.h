// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "SkyburnProtocolLootLibrary.generated.h"

class ALootContainer;
class APawn;
class UInventoryComponent;
class ASkyburnProtocolPlayerState;

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolLootLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static ESkyburnProtocolRaidRarity RollRaidRarity(const UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType);

	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static TArray<FSkyburnProtocolItemStack> RollContainerLoot(const UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType);

	UFUNCTION(BlueprintCallable, Category = "Loot", meta = (WorldContext = "WorldContext"))
	static ALootContainer* SpawnContainer(UObject* WorldContext, ESkyburnProtocolLootContainerType ContainerType, const FVector& Location, const FRotator& Rotation);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static UInventoryComponent* GetPawnInventory(APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static ASkyburnProtocolPlayerState* GetSkyburnProtocolPlayerState(APawn* Pawn);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static bool IsWithinInteractRange(const AActor* Actor, const APawn* Pawn, float Range = 320.f);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	static FLinearColor NeutralContainerColor();

	static const FSkyburnProtocolItemRow* FindItemRow(const UObject* WorldContext, FName ItemId);
	static int32 GetMaxStack(const UObject* WorldContext, FName ItemId);
};
