// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/InventorySlotWidget.h"
#include "UI/InventoryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Styling/SlateBrush.h"

void UInventorySlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree || Frame)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SlotRoot"));
	WidgetTree->RootWidget = Root;

	Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SlotFrame"));
	NameLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SlotName"));
	CountLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SlotCount"));
	NameLabel->SetJustification(ETextJustify::Center);
	CountLabel->SetJustification(ETextJustify::Right);

	if (UCanvasPanelSlot* FrameSlot = Root->AddChildToCanvas(Frame))
	{
		FrameSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		FrameSlot->SetOffsets(FMargin(0.f));
	}
	if (UCanvasPanelSlot* NameSlot = Root->AddChildToCanvas(NameLabel))
	{
		NameSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		NameSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NameSlot->SetSize(FVector2D(84.f, 28.f));
	}
	if (UCanvasPanelSlot* CountSlot = Root->AddChildToCanvas(CountLabel))
	{
		CountSlot->SetAnchors(FAnchors(1.f, 1.f));
		CountSlot->SetAlignment(FVector2D(1.f, 1.f));
		CountSlot->SetPosition(FVector2D(-4.f, -2.f));
		CountSlot->SetSize(FVector2D(36.f, 14.f));
	}

	RefreshVisual();
}

void UInventorySlotWidget::Setup(UInventoryWidget* InOwner, ESkyburnProtocolInvColumn InColumn, int32 InIndex, ESkyburnProtocolEquipSlot InEquipSlot)
{
	OwnerInventory = InOwner;
	Column = InColumn;
	Index = InIndex;
	EquipSlot = InEquipSlot;
}

void UInventorySlotWidget::SetStack(const FSkyburnProtocolItemStack& Stack, bool bInLocked, const FString& InEmptyLabel)
{
	if (!Frame)
	{
		NativeOnInitialized();
	}
	CurrentStack = Stack;
	bLocked = bInLocked;
	EmptyLabel = InEmptyLabel;
	RefreshVisual();
	SetToolTipText(BuildTooltip());
}

void UInventorySlotWidget::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	RefreshVisual();
}

void UInventorySlotWidget::RefreshVisual()
{
	if (!Frame || !NameLabel || !CountLabel)
	{
		return;
	}

	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(bLocked ? FLinearColor(0.05f, 0.05f, 0.06f, 0.55f) : FLinearColor(0.07f, 0.07f, 0.08f, 0.88f));
	Brush.OutlineSettings.CornerRadii = FVector4(4.f, 4.f, 4.f, 4.f);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Brush.OutlineSettings.Width = bSelected ? 1.8f : 1.1f;
	Brush.OutlineSettings.Color = bSelected ? FLinearColor(0.86f, 0.86f, 0.82f, 0.95f) : FLinearColor(0.42f, 0.43f, 0.45f, 0.7f);
	Frame->SetBrush(Brush);

	FString Name;
	if (bLocked)
	{
		Name = TEXT("X");
	}
	else if (CurrentStack.IsValid())
	{
		if (const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, CurrentStack.ItemId))
		{
			Name = Row->DisplayName.ToString();
		}
		else
		{
			Name = CurrentStack.ItemId.ToString();
		}
	}
	else
	{
		Name = EmptyLabel;
	}

	NameLabel->SetText(FText::FromString(Name));
	NameLabel->SetColorAndOpacity(FSlateColor(bLocked ? FLinearColor(0.55f, 0.56f, 0.58f, 0.45f) : FLinearColor(0.9f, 0.9f, 0.88f, 0.95f)));
	CountLabel->SetText(CurrentStack.IsValid() && CurrentStack.Quantity > 1 ? FText::AsNumber(CurrentStack.Quantity) : FText::GetEmpty());
	CountLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.83f, 0.8f, 0.9f)));
}

FText UInventorySlotWidget::BuildTooltip() const
{
	if (bLocked)
	{
		return FText::FromString(TEXT("Locked. Equip a rig to unlock this gear slot."));
	}
	if (!CurrentStack.IsValid())
	{
		return EmptyLabel.IsEmpty() ? FText::GetEmpty() : FText::FromString(EmptyLabel);
	}

	FString Tip;
	if (const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, CurrentStack.ItemId))
	{
		Tip = Row->DisplayName.ToString();
		if (CurrentStack.Quantity > 1)
		{
			Tip += FString::Printf(TEXT("  x%d"), CurrentStack.Quantity);
		}
		if (Row->Damage > 0.f)
		{
			Tip += FString::Printf(TEXT("\nDamage %.0f"), Row->Damage);
		}
		if (Row->MagazineSize > 0)
		{
			Tip += FString::Printf(TEXT("\nMagazine %d"), Row->MagazineSize);
		}
		if (Row->MaxStack > 1)
		{
			Tip += FString::Printf(TEXT("\nStack %d / %d"), CurrentStack.Quantity, Row->MaxStack);
		}
		if (Row->VendorValue > 0)
		{
			Tip += FString::Printf(TEXT("\nValue %d"), Row->VendorValue);
		}
	}
	else
	{
		Tip = CurrentStack.ItemId.ToString();
	}
	return FText::FromString(Tip);
}

FReply UInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!OwnerInventory || bLocked)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton || InMouseEvent.IsShiftDown())
	{
		OwnerInventory->HandleQuickTransfer(this);
		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && CurrentStack.IsValid())
	{
		return FReply::Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
	}
	return FReply::Handled();
}

void UInventorySlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	UInventoryDragDropOp* Op = NewObject<UInventoryDragDropOp>(this);
	Op->Column = Column;
	Op->Index = Index;
	Op->EquipSlot = EquipSlot;
	Op->Stack = CurrentStack;
	Op->Pivot = EDragPivot::CenterCenter;

	UInventorySlotWidget* Visual = CreateWidget<UInventorySlotWidget>(GetOwningPlayer(), UInventorySlotWidget::StaticClass());
	if (Visual)
	{
		Visual->Setup(OwnerInventory, Column, Index, EquipSlot);
		Visual->SetStack(CurrentStack);
		Op->DefaultDragVisual = Visual;
	}
	OutOperation = Op;
}

bool UInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (UInventoryDragDropOp* Op = Cast<UInventoryDragDropOp>(InOperation))
	{
		if (OwnerInventory)
		{
			OwnerInventory->HandleDrop(Op, this);
			return true;
		}
	}
	return false;
}

void UInventorySlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	SetSelected(true);
}

void UInventorySlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	SetSelected(false);
}
