// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/TravelTransitionWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"

void UTravelTransitionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TravelRoot"));
	WidgetTree->RootWidget = Root;

	UBorder* Fade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TravelFade"));
	Fade->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.04f, 0.92f));
	if (UCanvasPanelSlot* FadeSlot = Root->AddChildToCanvas(Fade))
	{
		FadeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		FadeSlot->SetOffsets(FMargin(0.f));
	}

	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TravelLabel"));
	Label->SetText(FText::FromString(TEXT("Traveling")));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 26;
	Label->SetFont(Font);
	Label->SetJustification(ETextJustify::Center);
	if (UCanvasPanelSlot* LabelSlot = Root->AddChildToCanvas(Label))
	{
		LabelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		LabelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		LabelSlot->SetSize(FVector2D(520.f, 48.f));
	}
}

void UTravelTransitionWidget::Setup(const FText& Destination)
{
	if (UTextBlock* Label = Cast<UTextBlock>(WidgetTree ? WidgetTree->FindWidget(TEXT("TravelLabel")) : nullptr))
	{
		Label->SetText(Destination);
	}
}
