// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenContextPromptWidget.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UHavenContextPromptWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PromptRoot"));
	WidgetTree->RootWidget = Root;
	Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptFrame"));
	// Plain text only: no background panel, no border.
	FSlateBrush NoPanel;
	NoPanel.DrawAs = ESlateBrushDrawType::NoDrawType;
	Frame->SetBrush(NoPanel);
	Frame->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	Frame->SetPadding(FMargin(0.f));
	Label = HavenUi::MakeLabel(WidgetTree, TEXT("PromptLabel"), TEXT("E  Use"), 15, HavenUi::White());
	Label->SetJustification(ETextJustify::Center);
	{
		FSlateFontInfo Font = Label->GetFont();
		Font.OutlineSettings.OutlineSize = 1;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		Label->SetFont(Font);
	}
	Frame->SetContent(Label);
	HavenUi::Place(Root, Frame, FVector2D::ZeroVector, FVector2D(220.f, 52.f));
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UHavenContextPromptWidget::SetPrompt(const FText& Action)
{
	if (Label)
	{
		Label->SetText(FText::FromString(FString::Printf(TEXT("E  %s"), *Action.ToString())));
	}
}

void UHavenContextPromptWidget::SetRawPrompt(const FText& Text)
{
	if (Label)
	{
		Label->SetText(Text);
	}
}

void UHavenContextPromptWidget::SetVerticalCasinoPrompt()
{
	if (Label)
	{
		Label->SetText(FText::FromString(TEXT("[E] Play\n[F] Exchange")));
		Label->SetJustification(ETextJustify::Center);
	}
}

void UHavenContextPromptWidget::SetPromptAlpha(float Alpha)
{
	SetRenderOpacity(FMath::Clamp(Alpha, 0.f, 1.f));
}
