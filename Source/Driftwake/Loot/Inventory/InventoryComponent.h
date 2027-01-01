// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/DriftwakeTypes.h"
#include "Loot/DriftwakeLootTypes.h"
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
	const TArray<FDriftwakeItemStack>& GetBackpack() const { return CompactBackpack; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearAll();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FDriftwakeItemStack> DumpAllItems() const;

	/** Other players can see worn/held cosmetics and weapons, never backpack contents. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleHeldItemId() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleArmorItemId() const { return VisibleArmorItemId; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleBackpackItemId() const { return VisibleBackpackItemId; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FDriftwakeItemStack GetGridSlot(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FDriftwakeItemStack GetEquipment(EDriftwakeEquipSlot Slot) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 CountItem(FName ItemId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetCapacity() const { return Capacity; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetCapacity(int32 NewCapacity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetInventoryKind(EDriftwakeInventoryKind Kind) { InventoryKind = Kind; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	EDriftwakeInventoryKind GetInventoryKind() const { return InventoryKind; }

	/** Server-only. Moves Quantity of the stack at FromIndex into Target. */
	bool TransferTo(UInventoryComponent* Target, int32 FromIndex, int32 Quantity);

	bool EquipFromGrid(int32 GridIndex);
	bool UnequipToGrid(EDriftwakeEquipSlot Slot);
	bool SwapGridSlots(int32 A, int32 B);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerMoveToHotbar(int32 BackpackIndex, int32 HotbarIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSwapGridSlots(int32 A, int32 B);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerEquipFromGrid(int32 GridIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerUnequip(EDriftwakeEquipSlot Slot);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerTransferTo(UInventoryComponent* Target, int32 FromIndex, int32 Quantity);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSetActiveHotbarIndex(int32 Index);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FDriftwakeInventoryChanged OnInventoryChanged;

protected:
	UFUNCTION()
	void OnRep_Backpack();

	UFUNCTION()
	void OnRep_Hotbar();

	UFUNCTION()
	void OnRep_Equipment();

	void EnsureGrid();
	void RefreshHotbarLinks();
	void RefreshCompactView();
	void RefreshVisibleGear();
	void ApplyArmorShields();
	void NotifyChanged();
	bool HasOwnerAuthority() const;
	bool ValidateClientPawnDistance(const AActor* Other) const;
	int32 FindStackIndex(FName ItemId) const;
	int32 FindEmptySlot() const;
	int32 FindStackableSlot(const FDriftwakeItemStack& Stack, int32 MaxStack) const;

	/** Grid backpack. Slots 0-5 are the hotbar. Contents replicate to the owning client only. */
	UPROPERTY(ReplicatedUsing = OnRep_Backpack, VisibleAnywhere, Category = "Inventory")
	TArray<FDriftwakeItemStack> Backpack;

	/** Occupied stacks only. Kept so existing HUD and widgets keep working. */
	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TArray<FDriftwakeItemStack> CompactBackpack;

	/** Linked view of backpack slots 1-6. Owner-only. */
	UPROPERTY(ReplicatedUsing = OnRep_Hotbar, VisibleAnywhere, Category = "Inventory")
	TArray<FDriftwakeItemStack> Hotbar;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FDriftwakeItemStack EquippedGun;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FDriftwakeItemStack EquippedArmor;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FDriftwakeItemStack EquippedBackpack;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	int32 ActiveHotbarIndex = 0;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	int32 Capacity = 20;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	EDriftwakeInventoryKind InventoryKind = EDriftwakeInventoryKind::Backpack;

	/** Public silhouettes only. No rarity, tier, or backpack contents. */
	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleHeldItemId = NAME_None;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleArmorItemId = NAME_None;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleBackpackItemId = NAME_None;

	float LastTransferServerTime = -100.f;
};
