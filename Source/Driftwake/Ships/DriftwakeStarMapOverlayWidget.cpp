// Copyright Driftwake. All Rights Reserved.

#include "Ships/DriftwakeStarMapOverlayWidget.h"
#include "Ships/DriftwakeStarMapActor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void UDriftwakeStarMapOverlayWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UDriftwakeStarMapOverlayWidget::BuildLayout()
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
	LandButton->OnClicked.AddDynamic(this, &UDriftwakeStarMapOverlayWidget::OnLandClicked);
	BackButton->OnClicked.AddDynamic(this, &UDriftwakeStarMapOverlayWidget::OnBackClicked);

	auto Place = [this](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(Widget))
		{
			Slot->SetAnchors(FAnchors(0.5f, 0.5f));
			Slot->SetAlignment(FVector2D(0.5f, 0.5f));
			Slot->SetPosition(Pos);
			Slot->SetSize(Size);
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

void UDriftwakeStarMapOverlayWidget::BindStarMap(ADriftwakeStarMapActor* InStarMap)
{
	StarMap = InStarMap;
}

void UDriftwakeStarMapOverlayWidget::SetHoverName(const FText& Name)
{
	if (HoverLabel)
	{
		HoverLabel->SetText(Name);
	}
}

void UDriftwakeStarMapOverlayWidget::ShowAvailability(EDriftwakePlanet Planet, const FText& Title, const FText& Availability)
{
	(void)Planet;
	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(Title.ToString() + TEXT("\n") + Availability.ToString()));
	}
	if (LandButton) LandButton->SetVisibility(ESlateVisibility::Visible);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Visible);
}

void UDriftwakeStarMapOverlayWidget::ClearSelection()
{
	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(TEXT("Click a planet.")));
	}
	if (LandButton) LandButton->SetVisibility(ESlateVisibility::Collapsed);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UDriftwakeStarMapOverlayWidget::OnLandClicked()
{
	if (ADriftwakeStarMapActor* Map = StarMap.Get())
	{
		Map->ConfirmTravel();
	}
}

void UDriftwakeStarMapOverlayWidget::OnBackClicked()
{
	if (ADriftwakeStarMapActor* Map = StarMap.Get())
	{
		Map->ClearSelection();
	}
}
