// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/InventoryWidget.h"
#include "UI/InventorySlotWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "GameFramework/PlayerController.h"
#include "Styling/SlateBrush.h"

namespace
{
	const ESkyburnProtocolEquipSlot EquipOrder[] = {
		ESkyburnProtocolEquipSlot::Helmet,
		ESkyburnProtocolEquipSlot::Armor,
		ESkyburnProtocolEquipSlot::Rig,
		ESkyburnProtocolEquipSlot::Backpack,
		ESkyburnProtocolEquipSlot::Gun,
		ESkyburnProtocolEquipSlot::Secondary,
		ESkyburnProtocolEquipSlot::Melee,
		ESkyburnProtocolEquipSlot::Gadget
	};

	FString EquipLabel(ESkyburnProtocolEquipSlot EqSlot)
	{
		switch (EqSlot)
		{
		case ESkyburnProtocolEquipSlot::Helmet: return TEXT("Helmet");
		case ESkyburnProtocolEquipSlot::Armor: return TEXT("Vest");
		case ESkyburnProtocolEquipSlot::Rig: return TEXT("Rig");
		case ESkyburnProtocolEquipSlot::Backpack: return TEXT("Backpack");
		case ESkyburnProtocolEquipSlot::Gun: return TEXT("Primary");
		case ESkyburnProtocolEquipSlot::Secondary: return TEXT("Secondary");
		case ESkyburnProtocolEquipSlot::Melee: return TEXT("Melee");
		case ESkyburnProtocolEquipSlot::Gadget: return TEXT("Gadget");
		default: return TEXT("Gear");
		}
	}
}

void UInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UInventoryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (CachedPC.IsValid())
	{
		RefreshSlots();
	}
}

void UInventoryWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("InvRoot"));
	WidgetTree->RootWidget = RootCanvas;

	Window = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InvWindow"));
	FSlateBrush WindowBrush;
	WindowBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	WindowBrush.TintColor = FSlateColor(FLinearColor(0.035f, 0.036f, 0.04f, 0.86f));
	WindowBrush.OutlineSettings.CornerRadii = FVector4(10.f, 10.f, 10.f, 10.f);
	WindowBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	WindowBrush.OutlineSettings.Width = 1.2f;
	WindowBrush.OutlineSettings.Color = FLinearColor(0.55f, 0.56f, 0.58f, 0.45f);
	Window->SetBrush(WindowBrush);
	Window->SetPadding(FMargin(16.f));

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InvColumns"));
	Window->SetContent(Columns);

	auto MakeColumn = [this](const FName& Name) -> UVerticalBox*
	{
		return WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), Name);
	};

	UVerticalBox* LeftBox = MakeColumn(TEXT("LeftColumn"));
	LeftTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LeftTitle"));
	LeftTitle->SetText(FText::FromString(TEXT("LOOT")));
	LeftGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("LeftGrid"));
	LeftColumn = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("LeftBorder"));
	LeftColumn->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	LeftColumn->SetContent(LeftBox);
	LeftBox->AddChildToVerticalBox(LeftTitle);
	LeftBox->AddChildToVerticalBox(LeftGrid);

	UVerticalBox* BagBox = MakeColumn(TEXT("BagColumn"));
	BagTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BagTitle"));
	BagTitle->SetText(FText::FromString(TEXT("BAG")));
	BagGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("BagGrid"));
	BagBox->AddChildToVerticalBox(BagTitle);
	BagBox->AddChildToVerticalBox(BagGrid);

	EquipBox = MakeColumn(TEXT("EquipColumn"));
	EquipTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("EquipTitle"));
	EquipTitle->SetText(FText::FromString(TEXT("EQUIPMENT")));
	EquipBox->AddChildToVerticalBox(EquipTitle);

	EquipSlots.Reset();
	for (int32 i = 0; i < UE_ARRAY_COUNT(EquipOrder); ++i)
	{
		UInventorySlotWidget* SlotWidget = MakeSlot(*FString::Printf(TEXT("Equip%d"), i), ESkyburnProtocolInvColumn::Equip, i, EquipOrder[i]);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(168.f);
		Box->SetHeightOverride(46.f);
		Box->AddChild(SlotWidget);
		if (UVerticalBoxSlot* Added = EquipBox->AddChildToVerticalBox(Box))
		{
			Added->SetPadding(FMargin(0.f, 3.f));
		}
		EquipSlots.Add(SlotWidget);
		if (EquipOrder[i] == ESkyburnProtocolEquipSlot::Armor)
		{
			PlateRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PlateRow"));
			PlateSlots.Reset();
			for (int32 p = 0; p < 4; ++p)
			{
				UInventorySlotWidget* Plate = MakeSlot(*FString::Printf(TEXT("Plate%d"), p), ESkyburnProtocolInvColumn::Plate, p);
				USizeBox* PlateBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
				PlateBox->SetWidthOverride(38.f);
				PlateBox->SetHeightOverride(28.f);
				PlateBox->AddChild(Plate);
				if (UHorizontalBoxSlot* PlateAdded = PlateRow->AddChildToHorizontalBox(PlateBox))
				{
					PlateAdded->SetPadding(FMargin(2.f, 0.f));
				}
				PlateSlots.Add(Plate);
			}
			EquipBox->AddChildToVerticalBox(PlateRow);
		}
	}

	UHorizontalBox* HotbarRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InvHotbar"));
	HotbarSlots.Reset();
	for (int32 i = 0; i < SkyburnProtocolConstants::HotbarSize; ++i)
	{
		UInventorySlotWidget* Hot = MakeSlot(*FString::Printf(TEXT("InvHotbar%d"), i), ESkyburnProtocolInvColumn::Hotbar, i);
		USizeBox* HotBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		HotBox->SetWidthOverride(42.f);
		HotBox->SetHeightOverride(42.f);
		HotBox->AddChild(Hot);
		HotbarRow->AddChildToHorizontalBox(HotBox);
		HotbarSlots.Add(Hot);
	}
	EquipBox->AddChildToVerticalBox(HotbarRow);

	if (UHorizontalBoxSlot* LeftAdded = Columns->AddChildToHorizontalBox(LeftColumn))
	{
		LeftAdded->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
		LeftAdded->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* BagAdded = Columns->AddChildToHorizontalBox(BagBox))
	{
		BagAdded->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
		BagAdded->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	if (UHorizontalBoxSlot* EquipAdded = Columns->AddChildToHorizontalBox(EquipBox))
	{
		EquipAdded->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	}

	Footer = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InvFooter"));
	UButton* TakeAll = MakeFooterButton(TEXT("TakeAll"), TEXT("Take All"));
	TakeAll->OnClicked.AddDynamic(this, &UInventoryWidget::OnTakeAll);
	UButton* Quick = MakeFooterButton(TEXT("QuickTransfer"), TEXT("Quick Transfer"));
	Quick->OnClicked.AddDynamic(this, &UInventoryWidget::OnQuickTransfer);
	UButton* CloseBtn = MakeFooterButton(TEXT("EscClose"), TEXT("Esc Close"));
	CloseBtn->OnClicked.AddDynamic(this, &UInventoryWidget::OnCloseClicked);
	Footer->AddChildToHorizontalBox(TakeAll);
	Footer->AddChildToHorizontalBox(Quick);
	Footer->AddChildToHorizontalBox(CloseBtn);

	if (UCanvasPanelSlot* WindowSlot = RootCanvas->AddChildToCanvas(Window))
	{
		WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		WindowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		WindowSlot->SetPosition(FVector2D(-70.f, 10.f));
		WindowSlot->SetSize(FVector2D(1080.f, 680.f));
	}
	if (UCanvasPanelSlot* FooterSlot = RootCanvas->AddChildToCanvas(Footer))
	{
		FooterSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		FooterSlot->SetAlignment(FVector2D(0.5f, 0.f));
		FooterSlot->SetPosition(FVector2D(-70.f, 360.f));
		FooterSlot->SetSize(FVector2D(520.f, 40.f));
	}
}

UInventorySlotWidget* UInventoryWidget::MakeSlot(const FName& Name, ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot)
{
	UInventorySlotWidget* SlotWidget = WidgetTree->ConstructWidget<UInventorySlotWidget>(UInventorySlotWidget::StaticClass(), Name);
	SlotWidget->Setup(this, Column, Index, EquipSlot);
	return SlotWidget;
}

UButton* UInventoryWidget::MakeFooterButton(const FName& Name, const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(FText::FromString(Label));
	Button->AddChild(Text);
	return Button;
}

void UInventoryWidget::RebuildBagSlots(int32 Capacity)
{
	if (!BagGrid || BuiltBagCapacity == Capacity)
	{
		return;
	}
	BagGrid->ClearChildren();
	BagSlots.Reset();
	const int32 Columns = 6;
	for (int32 i = 0; i < Capacity; ++i)
	{
		UInventorySlotWidget* SlotWidget = MakeSlot(*FString::Printf(TEXT("BagSlot%d"), i), ESkyburnProtocolInvColumn::Bag, i);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(72.f);
		Box->SetHeightOverride(56.f);
		Box->AddChild(SlotWidget);
		if (UUniformGridSlot* GridSlot = BagGrid->AddChildToUniformGrid(Box, i / Columns, i % Columns))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
		BagSlots.Add(SlotWidget);
	}
	BuiltBagCapacity = Capacity;
}

void UInventoryWidget::RebuildLeftSlots(int32 Capacity)
{
	if (!LeftGrid || BuiltLeftCapacity == Capacity)
	{
		return;
	}
	LeftGrid->ClearChildren();
	LeftSlots.Reset();
	const int32 Columns = 4;
	for (int32 i = 0; i < Capacity; ++i)
	{
		UInventorySlotWidget* SlotWidget = MakeSlot(*FString::Printf(TEXT("LeftSlot%d"), i), ESkyburnProtocolInvColumn::Left, i);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(72.f);
		Box->SetHeightOverride(56.f);
		Box->AddChild(SlotWidget);
		LeftGrid->AddChildToUniformGrid(Box, i / Columns, i % Columns);
		LeftSlots.Add(SlotWidget);
	}
	BuiltLeftCapacity = Capacity;
}

ASkyburnProtocolPlayerController* UInventoryWidget::GetSkyburnPC() const
{
	return Cast<ASkyburnProtocolPlayerController>(CachedPC.Get());
}

UInventoryComponent* UInventoryWidget::GetPlayerInventory() const
{
	if (APlayerController* PC = CachedPC.Get())
	{
		if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			return PS->GetInventory();
		}
	}
	return nullptr;
}

UInventoryComponent* UInventoryWidget::GetLeftInventory() const
{
	if (ASkyburnProtocolPlayerController* PC = GetSkyburnPC())
	{
		return PC->GetOpenContainerInventory();
	}
	return nullptr;
}

void UInventoryWidget::RefreshFromController(APlayerController* PC)
{
	CachedPC = PC;
	RefreshSlots();
}

void UInventoryWidget::RefreshSlots()
{
	ASkyburnProtocolPlayerController* PC = GetSkyburnPC();
	UInventoryComponent* Inv = GetPlayerInventory();
	if (!PC || !Inv)
	{
		return;
	}

	const bool bShowLeft = PC->ShouldShowInventoryLeftColumn();
	if (LeftColumn)
	{
		LeftColumn->SetVisibility(bShowLeft ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (LeftTitle)
	{
		LeftTitle->SetText(PC->GetInventoryLeftTitle());
	}

	if (bShowLeft)
	{
		if (PC->GetActiveLootContainer())
		{
			const TArray<FSkyburnProtocolItemStack>& Loot = PC->GetRevealedLoot();
			RebuildLeftSlots(FMath::Max(Loot.Num(), USkyburnProtocolInventoryConfig::GetSizes().LootSlots));
			for (int32 i = 0; i < LeftSlots.Num(); ++i)
			{
				LeftSlots[i]->SetStack(Loot.IsValidIndex(i) ? Loot[i] : FSkyburnProtocolItemStack());
			}
		}
		else if (UInventoryComponent* LeftInv = GetLeftInventory())
		{
			RebuildLeftSlots(LeftInv->GetCapacity());
			for (int32 i = 0; i < LeftSlots.Num(); ++i)
			{
				LeftSlots[i]->SetStack(LeftInv->GetGridSlot(i));
			}
		}
	}

	RebuildBagSlots(Inv->GetCapacity());
	if (BagTitle)
	{
		BagTitle->SetText(FText::FromString(FString::Printf(TEXT("BAG  %d"), Inv->GetCapacity())));
	}
	for (int32 i = 0; i < BagSlots.Num(); ++i)
	{
		BagSlots[i]->SetStack(Inv->GetGridSlot(i));
	}

	for (int32 i = 0; i < EquipSlots.Num(); ++i)
	{
		const ESkyburnProtocolEquipSlot EqSlot = EquipOrder[i];
		EquipSlots[i]->SetStack(Inv->GetEquipment(EqSlot), false, EquipLabel(EqSlot));
	}

	const int32 PlateCount = Inv->GetVestPlateSlots();
	if (PlateRow)
	{
		PlateRow->SetVisibility(PlateCount > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	for (int32 i = 0; i < PlateSlots.Num(); ++i)
	{
		PlateSlots[i]->SetVisibility(i < PlateCount ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		PlateSlots[i]->SetStack(Inv->GetPlateSlot(i), false, TEXT("Plate"));
	}

	const int32 Unlocked = Inv->GetUnlockedHotbarSlots();
	for (int32 i = 0; i < HotbarSlots.Num(); ++i)
	{
		const bool bLocked = i >= Unlocked;
		HotbarSlots[i]->SetStack(Inv->GetHotbarSlot(i), bLocked, FString::Printf(TEXT("%d"), i + 1));
	}
}

void UInventoryWidget::HandleDrop(UInventoryDragDropOp* Op, UInventorySlotWidget* Target)
{
	ASkyburnProtocolPlayerController* PC = GetSkyburnPC();
	if (!PC || !Op || !Target)
	{
		return;
	}
	PC->RequestInventoryDrop(Op->Column, Op->Index, Op->EquipSlot, Target->GetColumn(), Target->GetIndex(), Target->GetEquipSlot());
}

void UInventoryWidget::HandleQuickTransfer(UInventorySlotWidget* Source)
{
	if (ASkyburnProtocolPlayerController* PC = GetSkyburnPC())
	{
		if (Source)
		{
			PC->RequestInventoryQuickTransfer(Source->GetColumn(), Source->GetIndex(), Source->GetEquipSlot());
		}
	}
}

void UInventoryWidget::OnTakeAll()
{
	if (ASkyburnProtocolPlayerController* PC = GetSkyburnPC())
	{
		PC->RequestInventoryTakeAll();
	}
}

void UInventoryWidget::OnQuickTransfer()
{
	if (ASkyburnProtocolPlayerController* PC = GetSkyburnPC())
	{
		PC->RequestInventoryQuickTransferAll();
	}
}

void UInventoryWidget::OnCloseClicked()
{
	OnCloseRequested.ExecuteIfBound();
}
