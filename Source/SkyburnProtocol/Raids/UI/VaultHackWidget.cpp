// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/VaultHackWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UVaultHackWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("VaultHackRoot"));
	WidgetTree->RootWidget = Root;

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("VaultHackLabel"));
	Label->SetText(FText::FromString(TEXT("Cracking vault")));
	Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("VaultHackBar"));
	Bar->SetPercent(0.f);

	if (UCanvasPanelSlot* LabelSlot = Root->AddChildToCanvas(Label))
	{
		LabelSlot->SetAnchors(FAnchors(0.5f, 0.72f));
		LabelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		LabelSlot->SetSize(FVector2D(280.f, 28.f));
	}
	if (UCanvasPanelSlot* BarSlot = Root->AddChildToCanvas(Bar))
	{
		BarSlot->SetAnchors(FAnchors(0.5f, 0.76f));
		BarSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BarSlot->SetSize(FVector2D(320.f, 16.f));
	}
}

void UVaultHackWidget::SetProgress(float Progress, bool bVisible)
{
	SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Bar)
	{
		Bar->SetPercent(FMath::Clamp(Progress, 0.f, 1.f));
	}
}
