// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolShipTabletWidget.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Ships/SkyburnProtocolShipCargoComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"

void USkyburnProtocolShipTabletWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void USkyburnProtocolShipTabletWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TabletRoot"));
	WidgetTree->RootWidget = RootCanvas;

	Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TabletPanel"));
	Panel->SetBrushColor(FLinearColor(0.04f, 0.05f, 0.07f, 0.92f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TabletBody"));
	Body->SetText(FText::FromString(TEXT("SHIP TABLET")));
	FSlateFontInfo Font = Body->GetFont();
	Font.Size = 16;
	Body->SetFont(Font);
	Panel->AddChild(Body);

	if (UCanvasPanelSlot* NewSlot = RootCanvas->AddChildToCanvas(Panel))
	{
		NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NewSlot->SetSize(FVector2D(560.f, 420.f));
	}
}

void USkyburnProtocolShipTabletWidget::RefreshFromShip(const ASkyburnProtocolShipPawn* Ship)
{
	if (!Body || !Ship)
	{
		return;
	}

	FString Text = TEXT("SHIP TABLET\n");
	Text += Ship->GetShipDisplayName().ToString();
	Text += TEXT("\n\n");
	Text += FString::Printf(TEXT("Hull  %s\n"), Ship->GetHullPercent() > 0.66f ? TEXT("stable") : (Ship->GetHullPercent() > 0.33f ? TEXT("damaged") : TEXT("critical")));
	Text += FString::Printf(TEXT("Shield  %s\n"), Ship->GetMaxShield() <= 0.f ? TEXT("none") : (Ship->GetShieldPercent() > 0.5f ? TEXT("holding") : TEXT("low")));
	Text += FString::Printf(TEXT("Gear  %s\n"), Ship->IsGearDown() ? TEXT("down") : TEXT("up"));
	Text += FString::Printf(TEXT("Engines  %s\n"), Ship->AreEnginesReady() ? TEXT("ready") : TEXT("cold"));
	Text += TEXT("\nCargo hold\n");

	if (const USkyburnProtocolShipCargoComponent* Hold = Ship->GetShipCargo())
	{
		Text += FString::Printf(TEXT("%d / %d slots\n"), Hold->CountCargoSlotsUsed(), Hold->GetCargoCapacity());
		for (const FSkyburnProtocolItemStack& Stack : Hold->GetCargoStacks())
		{
			Text += FString::Printf(TEXT("  %s x%d\n"), *Stack.ItemId.ToString(), Stack.Quantity);
		}

		if (Ship->IsLanded())
		{
			Text += TEXT("\nLanded stash\n");
			for (const FSkyburnProtocolItemStack& Stack : Hold->GetStashStacks())
			{
				Text += FString::Printf(TEXT("  %s x%d\n"), *Stack.ItemId.ToString(), Stack.Quantity);
			}
			if (Hold->GetStashStacks().Num() == 0)
			{
				Text += TEXT("  empty\n");
			}
		}
		else
		{
			Text += TEXT("\nLand to use the secondary stash.\n");
		}
	}

	Text += TEXT("\nTab closes the tablet.");
	Body->SetText(FText::FromString(Text));
}
