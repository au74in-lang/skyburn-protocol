// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/DriftwakeTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDriftwakeInventoryChanged);

UCLASS(ClassGroup = (Driftwake), meta = (BlueprintSpawnableComponent))
class DRIFTWAKE_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(const FDriftwakeItemStack& Stack);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveToHotbar(int32 BackpackIndex, int32 HotbarIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FDriftwakeItemStack GetHotbarSlot(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetActiveHotbarIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetActiveHotbarIndex() const { return ActiveHotbarIndex; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<FDriftwakeItemStack>& GetBackpack() const { return Backpack; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearAll();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FDriftwakeItemStack> DumpAllItems() const;

	/** Other players can see worn/held cosmetics and weapons, never backpack contents. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleHeldItemId() const;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FDriftwakeInventoryChanged OnInventoryChanged;

protected:
	UFUNCTION()
	void OnRep_Backpack();

	UFUNCTION()
	void OnRep_Hotbar();

	UPROPERTY(ReplicatedUsing = OnRep_Backpack, VisibleAnywhere, Category = "Inventory")
	TArray<FDriftwakeItemStack> Backpack;

	UPROPERTY(ReplicatedUsing = OnRep_Hotbar, VisibleAnywhere, Category = "Inventory")
	TArray<FDriftwakeItemStack> Hotbar;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	int32 ActiveHotbarIndex = 0;
};
