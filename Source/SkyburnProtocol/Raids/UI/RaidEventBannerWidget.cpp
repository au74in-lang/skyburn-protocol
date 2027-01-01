// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/RaidEventBannerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

void URaidEventBannerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RaidBannerRoot"));
	WidgetTree->RootWidget = Root;

	BannerLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RaidBanner"));
	CountdownLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RaidCountdown"));
	BannerLabel->SetText(FText::GetEmpty());
	CountdownLabel->SetText(FText::GetEmpty());

	FSlateFontInfo BannerFont = BannerLabel->GetFont();
	BannerFont.Size = 22;
	BannerLabel->SetFont(BannerFont);
	BannerLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	BannerLabel->SetJustification(ETextJustify::Center);

	FSlateFontInfo CountFont = CountdownLabel->GetFont();
	CountFont.Size = 18;
	CountdownLabel->SetFont(CountFont);
	CountdownLabel->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.72f, 0.28f)));
	CountdownLabel->SetJustification(ETextJustify::Center);

	if (UCanvasPanelSlot* BannerSlot = Root->AddChildToCanvas(BannerLabel))
	{
		BannerSlot->SetAnchors(FAnchors(0.5f, 0.f));
		BannerSlot->SetAlignment(FVector2D(0.5f, 0.f));
		BannerSlot->SetPosition(FVector2D(0.f, 28.f));
		BannerSlot->SetSize(FVector2D(640.f, 36.f));
	}
	if (UCanvasPanelSlot* CountSlot = Root->AddChildToCanvas(CountdownLabel))
	{
		CountSlot->SetAnchors(FAnchors(0.5f, 0.f));
		CountSlot->SetAlignment(FVector2D(0.5f, 0.f));
		CountSlot->SetPosition(FVector2D(0.f, 64.f));
		CountSlot->SetSize(FVector2D(520.f, 28.f));
	}
}

void URaidEventBannerWidget::SetBanner(const FText& Message)
{
	if (BannerLabel)
	{
		BannerLabel->SetText(Message);
	}
}

void URaidEventBannerWidget::SetCountdown(const FText& Message, bool bVisible)
{
	if (CountdownLabel)
	{
		CountdownLabel->SetText(bVisible ? Message : FText::GetEmpty());
	}
}
