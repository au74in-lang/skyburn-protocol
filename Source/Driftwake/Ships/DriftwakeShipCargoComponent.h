// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeShipCargoComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDriftwakeShipCargoChanged);

/**
 * Ship cargo hold plus a 4-slot landed stash.
 * The stash is usable only while the ship is landed.
 */
UCLASS(ClassGroup = (Driftwake), meta = (BlueprintSpawnableComponent))
class DRIFTWAKE_API UDriftwakeShipCargoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDriftwakeShipCargoComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	void SetCargoCapacity(int32 NewCapacity);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 GetCargoCapacity() const { return CargoCapacity; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 GetStashCapacity() const { return DriftwakeShipHoldCapacity(); }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool AddToCargo(const FDriftwakeItemStack& Stack);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool AddToStash(const FDriftwakeItemStack& Stack, bool bShipLanded);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool RemoveFromCargo(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool RemoveFromStash(FName ItemId, int32 Quantity, bool bShipLanded);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	const TArray<FDriftwakeItemStack>& GetCargoStacks() const { return CargoStacks; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	const TArray<FDriftwakeItemStack>& GetStashStacks() const { return StashStacks; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 CountCargoSlotsUsed() const { return CargoStacks.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	TArray<FDriftwakeItemStack> DumpAll() const;

	UPROPERTY(BlueprintAssignable, Category = "Ship|Cargo")
	FDriftwakeShipCargoChanged OnCargoChanged;

protected:
	static int32 DriftwakeShipHoldCapacity();

	bool AddToArray(TArray<FDriftwakeItemStack>& Target, int32 Capacity, const FDriftwakeItemStack& Stack);
	bool RemoveFromArray(TArray<FDriftwakeItemStack>& Target, FName ItemId, int32 Quantity);

	UFUNCTION()
	void OnRep_Cargo();

	UPROPERTY(ReplicatedUsing = OnRep_Cargo, VisibleAnywhere, Category = "Ship|Cargo")
	TArray<FDriftwakeItemStack> CargoStacks;

	UPROPERTY(ReplicatedUsing = OnRep_Cargo, VisibleAnywhere, Category = "Ship|Cargo")
	TArray<FDriftwakeItemStack> StashStacks;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Ship|Cargo")
	int32 CargoCapacity = 6;
};
