// Copyright Driftwake. All Rights Reserved.

#include "UI/InventoryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Framework/DriftwakePlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "GameFramework/PlayerController.h"
#include "Core/DriftwakeTypes.h"

void UInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("InvRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InvPanel"));
	Panel->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.05f, 0.92f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InvBody"));
	Body->SetText(FText::FromString(TEXT("Inventory")));
	Panel->AddChild(Body);

	if (UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Panel))
	{
		Slot->SetAnchors(FAnchors(0.5f, 0.5f));
		Slot->SetAlignment(FVector2D(0.5f, 0.5f));
		Slot->SetSize(FVector2D(520.f, 420.f));
	}
}

void UInventoryWidget::RefreshFromController(APlayerController* PC)
{
	if (!Body || !PC)
	{
		return;
	}

	FString Text = TEXT("INVENTORY\n");
	if (ADriftwakePlayerState* PS = PC->GetPlayerState<ADriftwakePlayerState>())
	{
		Text += FString::Printf(TEXT("Currency: %d\n"), PS->GetCurrency());
		if (UInventoryComponent* Inv = PS->GetInventory())
		{
			for (const FDriftwakeItemStack& Stack : Inv->GetBackpack())
			{
				Text += FString::Printf(TEXT("%s x%d\n"), *Stack.ItemId.ToString(), Stack.Quantity);
			}
		}
	}
	Body->SetText(FText::FromString(Text));
}
