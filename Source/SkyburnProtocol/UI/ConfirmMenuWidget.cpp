// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/ConfirmMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"

void UConfirmMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ConfirmRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ConfirmPanel"));
	Panel->SetBrushColor(FLinearColor(0.06f, 0.06f, 0.07f, 0.94f));

	TitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ConfirmTitle"));
	BodyLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ConfirmBody"));
	Panel->AddChild(TitleLabel);

	UButton* ConfirmButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ConfirmYes"));
	UTextBlock* ConfirmText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ConfirmYesText"));
	ConfirmText->SetText(FText::FromString(TEXT("Confirm")));
	ConfirmButton->AddChild(ConfirmText);
	ConfirmButton->OnClicked.AddDynamic(this, &UConfirmMenuWidget::HandleConfirm);

	UButton* CancelButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ConfirmNo"));
	UTextBlock* CancelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ConfirmNoText"));
	CancelText->SetText(FText::FromString(TEXT("Cancel")));
	CancelButton->AddChild(CancelText);
	CancelButton->OnClicked.AddDynamic(this, &UConfirmMenuWidget::HandleCancel);

	if (UCanvasPanelSlot* NewSlot = Root->AddChildToCanvas(Panel))
	{
		NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NewSlot->SetSize(FVector2D(480.f, 240.f));
	}

	if (UCanvasPanelSlot* BodySlot = Root->AddChildToCanvas(BodyLabel))
	{
		BodySlot->SetAnchors(FAnchors(0.5f, 0.5f));
		BodySlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BodySlot->SetPosition(FVector2D(0.f, 30.f));
		BodySlot->SetSize(FVector2D(440.f, 140.f));
	}

	if (UCanvasPanelSlot* YesSlot = Root->AddChildToCanvas(ConfirmButton))
	{
		YesSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		YesSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		YesSlot->SetPosition(FVector2D(-80.f, 110.f));
		YesSlot->SetSize(FVector2D(140.f, 36.f));
	}
	if (UCanvasPanelSlot* NoSlot = Root->AddChildToCanvas(CancelButton))
	{
		NoSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		NoSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NoSlot->SetPosition(FVector2D(80.f, 110.f));
		NoSlot->SetSize(FVector2D(140.f, 36.f));
	}
}

void UConfirmMenuWidget::HandleConfirm()
{
	OnConfirm.ExecuteIfBound();
}

void UConfirmMenuWidget::HandleCancel()
{
	OnCancel.ExecuteIfBound();
}

void UConfirmMenuWidget::Setup(const FText& Title, const FText& InBody)
{
	if (TitleLabel) TitleLabel->SetText(Title);
	if (BodyLabel) BodyLabel->SetText(InBody);
}
