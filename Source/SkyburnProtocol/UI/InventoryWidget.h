// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "UI/InventorySlotWidget.h"
#include "InventoryWidget.generated.h"

class UTextBlock;
class UBorder;
class UButton;
class UUniformGridPanel;
class UVerticalBox;
class UHorizontalBox;
class UCanvasPanel;
class APlayerController;
class ALootContainer;
class UInventoryComponent;
class UInventoryDragDropOp;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void RefreshFromController(APlayerController* PC);
	void HandleDrop(UInventoryDragDropOp* Op, UInventorySlotWidget* Target);
	void HandleQuickTransfer(UInventorySlotWidget* Source);

	DECLARE_DELEGATE(FInventoryCloseRequested);
	FInventoryCloseRequested OnCloseRequested;

protected:
	void BuildLayout();
	void RebuildBagSlots(int32 Capacity);
	void RebuildLeftSlots(int32 Capacity);
	void RefreshSlots();
	UInventorySlotWidget* MakeSlot(const FName& Name, ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot = ESkyburnProtocolEquipSlot::Gun);
	UButton* MakeFooterButton(const FName& Name, const FString& Label);
	UInventoryComponent* GetPlayerInventory() const;
	UInventoryComponent* GetLeftInventory() const;
	ASkyburnProtocolPlayerController* GetSkyburnPC() const;

	UFUNCTION() void OnTakeAll();
	UFUNCTION() void OnQuickTransfer();
	UFUNCTION() void OnCloseClicked();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UBorder> Window;
	UPROPERTY() TObjectPtr<UBorder> LeftColumn;
	UPROPERTY() TObjectPtr<UTextBlock> LeftTitle;
	UPROPERTY() TObjectPtr<UUniformGridPanel> LeftGrid;
	UPROPERTY() TObjectPtr<UTextBlock> BagTitle;
	UPROPERTY() TObjectPtr<UUniformGridPanel> BagGrid;
	UPROPERTY() TObjectPtr<UTextBlock> EquipTitle;
	UPROPERTY() TObjectPtr<UVerticalBox> EquipBox;
	UPROPERTY() TObjectPtr<UHorizontalBox> PlateRow;
	UPROPERTY() TObjectPtr<UHorizontalBox> Footer;
	UPROPERTY() TArray<TObjectPtr<UInventorySlotWidget>> LeftSlots;
	UPROPERTY() TArray<TObjectPtr<UInventorySlotWidget>> BagSlots;
	UPROPERTY() TArray<TObjectPtr<UInventorySlotWidget>> EquipSlots;
	UPROPERTY() TArray<TObjectPtr<UInventorySlotWidget>> PlateSlots;
	UPROPERTY() TArray<TObjectPtr<UInventorySlotWidget>> HotbarSlots;

	TWeakObjectPtr<APlayerController> CachedPC;
	int32 BuiltBagCapacity = 0;
	int32 BuiltLeftCapacity = 0;
};
