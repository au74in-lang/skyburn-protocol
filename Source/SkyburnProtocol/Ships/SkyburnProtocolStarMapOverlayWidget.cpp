// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolStarMapOverlayWidget.h"
#include "Ships/SkyburnProtocolStarMapActor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void USkyburnProtocolStarMapOverlayWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void USkyburnProtocolStarMapOverlayWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StarOverlayRoot"));
	WidgetTree->RootWidget = RootCanvas;

	TitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StarTitle"));
	TitleLabel->SetText(FText::FromString(TEXT("STAR MAP")));
	HoverLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StarHover"));
	HoverLabel->SetText(FText::GetEmpty());
	DetailLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StarDetail"));
	DetailLabel->SetText(FText::FromString(TEXT("Click a planet.")));

	auto MakeButton = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("%s_Label"), *Name.ToString()));
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	LandButton = MakeButton(TEXT("LandBtn"), TEXT("Land"));
	BackButton = MakeButton(TEXT("BackBtn"), TEXT("Back"));
	LandButton->OnClicked.AddDynamic(this, &USkyburnProtocolStarMapOverlayWidget::OnLandClicked);
	BackButton->OnClicked.AddDynamic(this, &USkyburnProtocolStarMapOverlayWidget::OnBackClicked);

	auto Place = [this](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = RootCanvas->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	Place(TitleLabel, FVector2D(0.f, -300.f), FVector2D(320.f, 36.f));
	Place(HoverLabel, FVector2D(0.f, -260.f), FVector2D(280.f, 28.f));
	Place(DetailLabel, FVector2D(0.f, 220.f), FVector2D(560.f, 90.f));
	Place(LandButton, FVector2D(-80.f, 300.f), FVector2D(140.f, 40.f));
	Place(BackButton, FVector2D(80.f, 300.f), FVector2D(140.f, 40.f));

	LandButton->SetVisibility(ESlateVisibility::Collapsed);
	BackButton->SetVisibility(ESlateVisibility::Collapsed);
}

void USkyburnProtocolStarMapOverlayWidget::BindStarMap(ASkyburnProtocolStarMapActor* InStarMap)
{
	StarMap = InStarMap;
}

void USkyburnProtocolStarMapOverlayWidget::SetHoverName(const FText& Name)
{
	if (HoverLabel)
	{
		HoverLabel->SetText(Name);
	}
}

void USkyburnProtocolStarMapOverlayWidget::ShowAvailability(ESkyburnProtocolPlanet Planet, const FText& Title, const FText& Availability)
{
	(void)Planet;
	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(Title.ToString() + TEXT("\n") + Availability.ToString()));
	}
	if (LandButton) LandButton->SetVisibility(ESlateVisibility::Visible);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Visible);
}

void USkyburnProtocolStarMapOverlayWidget::ClearSelection()
{
	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(TEXT("Click a planet.")));
	}
	if (LandButton) LandButton->SetVisibility(ESlateVisibility::Collapsed);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Collapsed);
}

void USkyburnProtocolStarMapOverlayWidget::OnLandClicked()
{
	if (ASkyburnProtocolStarMapActor* Map = StarMap.Get())
	{
		Map->ConfirmTravel();
	}
}

void USkyburnProtocolStarMapOverlayWidget::OnBackClicked()
{
	if (ASkyburnProtocolStarMapActor* Map = StarMap.Get())
	{
		Map->ClearSelection();
	}
}
