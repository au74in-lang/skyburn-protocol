// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenResultBannerWidget.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UHavenResultBannerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BannerRoot"));
	WidgetTree->RootWidget = Root;
	Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BannerFrame"));
	HavenUi::StylePanel(Frame);
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BannerBox"));
	TitleLabel = HavenUi::MakeLabel(WidgetTree, TEXT("BannerTitle"), TEXT("WINNERS"), 20, HavenUi::Yellow());
	BodyLabel = HavenUi::MakeLabel(WidgetTree, TEXT("BannerBody"), TEXT(""), 14, HavenUi::White());
	Box->AddChildToVerticalBox(TitleLabel);
	Box->AddChildToVerticalBox(BodyLabel);
	Frame->SetContent(Box);
	if (UCanvasPanelSlot* BoxSlot = Root->AddChildToCanvas(Frame))
	{
		BoxSlot->SetAnchors(FAnchors(0.5f, 0.f));
		BoxSlot->SetAlignment(FVector2D(0.5f, 0.f));
		BoxSlot->SetPosition(FVector2D(0.f, 24.f));
		BoxSlot->SetSize(FVector2D(520.f, 120.f));
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UHavenResultBannerWidget::ShowBanner(const FString& Title, const FString& Body)
{
	if (TitleLabel) TitleLabel->SetText(FText::FromString(Title));
	if (BodyLabel) BodyLabel->SetText(FText::FromString(Body));
	Remain = 4.5f;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UHavenResultBannerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Remain > 0.f)
	{
		Remain -= InDeltaTime;
		if (Remain <= 0.f)
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
