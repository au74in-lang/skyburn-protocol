// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolShipCargoComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSkyburnProtocolShipCargoChanged);

/**
 * Ship cargo hold plus a 4-slot landed stash.
 * The stash is usable only while the ship is landed.
 */
UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API USkyburnProtocolShipCargoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkyburnProtocolShipCargoComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	void SetCargoCapacity(int32 NewCapacity);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 GetCargoCapacity() const { return CargoCapacity; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 GetStashCapacity() const { return SkyburnProtocolShipHoldCapacity(); }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool AddToCargo(const FSkyburnProtocolItemStack& Stack);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool AddToStash(const FSkyburnProtocolItemStack& Stack, bool bShipLanded);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool RemoveFromCargo(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	bool RemoveFromStash(FName ItemId, int32 Quantity, bool bShipLanded);

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	const TArray<FSkyburnProtocolItemStack>& GetCargoStacks() const { return CargoStacks; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	const TArray<FSkyburnProtocolItemStack>& GetStashStacks() const { return StashStacks; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	int32 CountCargoSlotsUsed() const { return CargoStacks.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Ship|Cargo")
	TArray<FSkyburnProtocolItemStack> DumpAll() const;

	UPROPERTY(BlueprintAssignable, Category = "Ship|Cargo")
	FSkyburnProtocolShipCargoChanged OnCargoChanged;

protected:
	static int32 SkyburnProtocolShipHoldCapacity();

	bool AddToArray(TArray<FSkyburnProtocolItemStack>& Target, int32 Capacity, const FSkyburnProtocolItemStack& Stack);
	bool RemoveFromArray(TArray<FSkyburnProtocolItemStack>& Target, FName ItemId, int32 Quantity);

	UFUNCTION()
	void OnRep_Cargo();

	UPROPERTY(ReplicatedUsing = OnRep_Cargo, VisibleAnywhere, Category = "Ship|Cargo")
	TArray<FSkyburnProtocolItemStack> CargoStacks;

	UPROPERTY(ReplicatedUsing = OnRep_Cargo, VisibleAnywhere, Category = "Ship|Cargo")
	TArray<FSkyburnProtocolItemStack> StashStacks;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Ship|Cargo")
	int32 CargoCapacity = 6;
};
