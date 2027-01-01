// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/DragDropOperation.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "InventorySlotWidget.generated.h"

class UBorder;
class UTextBlock;
class UInventoryWidget;
class UInventoryDragDropOp;

UENUM()
enum class ESkyburnProtocolInvColumn : uint8
{
	Left,
	Bag,
	Equip,
	Plate,
	Hotbar
};

UCLASS()
class SKYBURNPROTOCOL_API UInventoryDragDropOp : public UDragDropOperation
{
	GENERATED_BODY()

public:
	ESkyburnProtocolInvColumn Column = ESkyburnProtocolInvColumn::Bag;
	int32 Index = INDEX_NONE;
	ESkyburnProtocolEquipSlot EquipSlot = ESkyburnProtocolEquipSlot::Gun;
	FSkyburnProtocolItemStack Stack;
};

UCLASS()
class SKYBURNPROTOCOL_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	void Setup(UInventoryWidget* InOwner, ESkyburnProtocolInvColumn InColumn, int32 InIndex, ESkyburnProtocolEquipSlot InEquipSlot = ESkyburnProtocolEquipSlot::Gun);
	void SetStack(const FSkyburnProtocolItemStack& Stack, bool bLocked = false, const FString& EmptyLabel = FString());
	void SetSelected(bool bSelected);

	ESkyburnProtocolInvColumn GetColumn() const { return Column; }
	int32 GetIndex() const { return Index; }
	ESkyburnProtocolEquipSlot GetEquipSlot() const { return EquipSlot; }
	FSkyburnProtocolItemStack GetStack() const { return CurrentStack; }

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	void RefreshVisual();
	FText BuildTooltip() const;

	UPROPERTY()
	TObjectPtr<UInventoryWidget> OwnerInventory;

	UPROPERTY()
	TObjectPtr<UBorder> Frame;

	UPROPERTY()
	TObjectPtr<UTextBlock> NameLabel;

	UPROPERTY()
	TObjectPtr<UTextBlock> CountLabel;

	ESkyburnProtocolInvColumn Column = ESkyburnProtocolInvColumn::Bag;
	int32 Index = INDEX_NONE;
	ESkyburnProtocolEquipSlot EquipSlot = ESkyburnProtocolEquipSlot::Gun;
	FSkyburnProtocolItemStack CurrentStack;
	bool bLocked = false;
	bool bSelected = false;
	FString EmptyLabel;
};
