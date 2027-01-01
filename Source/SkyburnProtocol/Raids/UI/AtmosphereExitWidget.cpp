// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/AtmosphereExitWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UAtmosphereExitWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("AtmoRoot"));
	WidgetTree->RootWidget = Root;

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("AtmoLabel"));
	Label->SetText(FText::FromString(TEXT("Leaving atmosphere")));
	Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("AtmoBar"));
	Bar->SetPercent(0.f);

	if (UCanvasPanelSlot* LabelSlot = Root->AddChildToCanvas(Label))
	{
		LabelSlot->SetAnchors(FAnchors(0.5f, 0.8f));
		LabelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		LabelSlot->SetSize(FVector2D(280.f, 28.f));
	}
	if (UCanvasPanelSlot* BarSlot = Root->AddChildToCanvas(Bar))
	{
		BarSlot->SetAnchors(FAnchors(0.5f, 0.84f));
		BarSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BarSlot->SetSize(FVector2D(320.f, 16.f));
	}
}

void UAtmosphereExitWidget::SetProgress(float Progress)
{
	if (Bar)
	{
		Bar->SetPercent(FMath::Clamp(Progress, 0.f, 1.f));
	}
}
