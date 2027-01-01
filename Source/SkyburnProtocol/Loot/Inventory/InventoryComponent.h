// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSkyburnProtocolInventoryChanged);

UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(const FSkyburnProtocolItemStack& Stack);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveToHotbar(int32 BackpackIndex, int32 HotbarIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FSkyburnProtocolItemStack GetHotbarSlot(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetUnlockedHotbarSlots() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetRigSlots() const;

	bool GrantVest(int32 Tier);
	bool GrantRig(int32 Slots);
	bool GrantBackpack(int32 Tier);
	bool GrantHelmet();
	bool RepairVestWithPlate();
	void SyncArmorFromEquipment();
	void RefreshCarryCapacity();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetActiveHotbarIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetActiveHotbarIndex() const { return ActiveHotbarIndex; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<FSkyburnProtocolItemStack>& GetBackpack() const { return CompactBackpack; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearAll();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> DumpAllItems() const;

	/** Other players can see worn/held cosmetics and weapons, never backpack contents. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleHeldItemId() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleArmorItemId() const { return VisibleArmorItemId; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetVisibleBackpackItemId() const { return VisibleBackpackItemId; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FSkyburnProtocolItemStack GetGridSlot(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FSkyburnProtocolItemStack GetEquipment(ESkyburnProtocolEquipSlot Slot) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FSkyburnProtocolItemStack GetPlateSlot(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetVestPlateSlots() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 CountItem(FName ItemId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetCapacity() const { return Capacity; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetCapacity(int32 NewCapacity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetInventoryKind(ESkyburnProtocolInventoryKind Kind) { InventoryKind = Kind; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	ESkyburnProtocolInventoryKind GetInventoryKind() const { return InventoryKind; }

	/** Server-only. Moves Quantity of the stack at FromIndex into Target. */
	bool TransferTo(UInventoryComponent* Target, int32 FromIndex, int32 Quantity);

	bool EquipFromGrid(int32 GridIndex);
	bool EquipFromGridToSlot(int32 GridIndex, ESkyburnProtocolEquipSlot Slot);
	bool UnequipToGrid(ESkyburnProtocolEquipSlot Slot);
	bool SwapGridSlots(int32 A, int32 B);
	bool SetGridSlot(int32 Index, const FSkyburnProtocolItemStack& Stack);
	bool MoveGridSlotTo(UInventoryComponent* Target, int32 FromIndex, int32 ToIndex);
	bool QuickTransferSlot(UInventoryComponent* Target, int32 FromIndex);
	int32 TakeAllFrom(UInventoryComponent* Source);
	bool InsertPlateFromGrid(int32 GridIndex, int32 PlateIndex);
	bool RemovePlateToGrid(int32 PlateIndex);
	bool AssignHotbarFromGrid(int32 GridIndex, int32 HotbarIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerMoveToHotbar(int32 BackpackIndex, int32 HotbarIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSwapGridSlots(int32 A, int32 B);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerEquipFromGrid(int32 GridIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerUnequip(ESkyburnProtocolEquipSlot Slot);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerTransferTo(UInventoryComponent* Target, int32 FromIndex, int32 Quantity);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSetActiveHotbarIndex(int32 Index);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerMoveGridSlotTo(UInventoryComponent* Target, int32 FromIndex, int32 ToIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerQuickTransferSlot(UInventoryComponent* Target, int32 FromIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerTakeAllFrom(UInventoryComponent* Source);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerEquipFromGridToSlot(int32 GridIndex, ESkyburnProtocolEquipSlot Slot);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerInsertPlateFromGrid(int32 GridIndex, int32 PlateIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRemovePlateToGrid(int32 PlateIndex);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FSkyburnProtocolInventoryChanged OnInventoryChanged;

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
	void EnsureLoadout();
	void StowLockedGear();
	void MigrateLegacyRigSlot();
	void FillVestPlates();
	bool PlaceInLoadout(const FSkyburnProtocolItemStack& Stack, const FSkyburnProtocolItemRow* Row);
	bool HasOwnerAuthority() const;
	bool ValidateClientPawnDistance(const AActor* Other) const;
	int32 FindStackIndex(FName ItemId) const;
	int32 FindEmptySlot() const;
	int32 FindStackableSlot(const FSkyburnProtocolItemStack& Stack, int32 MaxStack) const;
	int32 OccupiedSlotCount() const;
	FSkyburnProtocolItemStack* MutableEquipment(ESkyburnProtocolEquipSlot Slot);
	const FSkyburnProtocolItemStack* ConstEquipment(ESkyburnProtocolEquipSlot Slot) const;
	bool CanPlaceInEquipSlot(const FSkyburnProtocolItemRow* Row, ESkyburnProtocolEquipSlot Slot) const;
	ESkyburnProtocolProgressionTier BackpackTier() const;

	/** Grid backpack. Contents replicate to the owning client only. */
	UPROPERTY(ReplicatedUsing = OnRep_Backpack, VisibleAnywhere, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> Backpack;

	/** Occupied stacks only. Kept so existing HUD and widgets keep working. */
	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> CompactBackpack;

	/** Linked view of hotbar slots. Owner-only. */
	UPROPERTY(ReplicatedUsing = OnRep_Hotbar, VisibleAnywhere, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> Hotbar;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedGun;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedSecondary;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedArmor;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedBackpack;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedHelmet;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedRig;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedMelee;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	FSkyburnProtocolItemStack EquippedGadget;

	/** Plates seated in the worn vest. Count follows vest bars. */
	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> VestPlates;

	/** Utility slots unlocked by the equipped rig. Index 0 is hotbar slot 3. */
	UPROPERTY(ReplicatedUsing = OnRep_Equipment, VisibleAnywhere, Category = "Inventory")
	TArray<FSkyburnProtocolItemStack> GearSlots;

	FName AppliedArmorId = NAME_None;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	int32 ActiveHotbarIndex = 0;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	int32 Capacity = 8;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	ESkyburnProtocolInventoryKind InventoryKind = ESkyburnProtocolInventoryKind::Backpack;

	/** Public silhouettes only. No rarity, tier, or backpack contents. */
	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleHeldItemId = NAME_None;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleArmorItemId = NAME_None;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Inventory")
	FName VisibleBackpackItemId = NAME_None;

	float LastTransferServerTime = -100.f;
};
