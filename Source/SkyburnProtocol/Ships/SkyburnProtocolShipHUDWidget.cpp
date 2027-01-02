// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolShipHUDWidget.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "UI/SkyburnProtocolCompassWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void USkyburnProtocolShipHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void USkyburnProtocolShipHUDWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ShipHudRoot"));
	WidgetTree->RootWidget = RootCanvas;

	HullBar = MakeBar(TEXT("HullBar"), FLinearColor(0.82f, 0.78f, 0.7f));
	ShieldBar = MakeBar(TEXT("ShieldBar"), FLinearColor(0.32f, 0.62f, 0.95f));
	StartupBar = MakeBar(TEXT("StartupBar"), FLinearColor(0.95f, 0.72f, 0.28f));
	ExitBar = MakeBar(TEXT("ExitBar"), FLinearColor(0.9f, 0.9f, 0.88f));
	ShipLabel = MakeLabel(TEXT("ShipLabel"), TEXT("Loan Skiff"), 18);
	PromptLabel = MakeLabel(TEXT("PromptLabel"), TEXT(""), 15);
	StartupLabel = MakeLabel(TEXT("StartupLabel"), TEXT("Hold F to start engines"), 15);
	ExitLabel = MakeLabel(TEXT("ExitLabel"), TEXT("Leaving ship"), 15);
	Compass = WidgetTree->ConstructWidget<USkyburnProtocolCompassWidget>(USkyburnProtocolCompassWidget::StaticClass(), TEXT("ShipCompass"));

	auto Place = [this](UWidget* Widget, const FAnchors& Anchors, const FVector2D& Align, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = RootCanvas->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(Anchors);
			NewSlot->SetAlignment(Align);
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	const FVector2D Viewport = UWidgetLayoutLibrary::GetViewportSize(this);
	const float Scale = Viewport.Y > 1.f ? FMath::Clamp(Viewport.Y / 1080.f, 0.65f, 2.f) : 1.f;
	Place(Compass, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 10.f), FVector2D(600.f * Scale, 46.f * Scale));
	// Leave the area directly above the on-foot health and plate bars free for boost.
	Place(ShipLabel, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f * Scale, -122.f * Scale), FVector2D(280.f * Scale, 24.f * Scale));
	Place(HullBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f * Scale, -98.f * Scale), FVector2D(260.f * Scale, 14.f * Scale));
	Place(ShieldBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f * Scale, -82.f * Scale), FVector2D(260.f * Scale, 12.f * Scale));

	BoostBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("BoostBar"));
	FProgressBarStyle BoostStyle = BoostBar->GetWidgetStyle();
	FSlateBrush EmptyBrush;
	EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	BoostStyle.BackgroundImage = EmptyBrush;
	FSlateBrush FillBrush;
	FillBrush.DrawAs = ESlateBrushDrawType::Image;
	FillBrush.TintColor = FSlateColor(FLinearColor::White);
	BoostStyle.FillImage = FillBrush;
	BoostStyle.MarqueeImage = EmptyBrush;
	BoostBar->SetWidgetStyle(BoostStyle);
	BoostBar->SetFillColorAndOpacity(FLinearColor::White);
	BoostBar->SetPercent(1.f);
	BoostBar->SetVisibility(ESlateVisibility::Collapsed);
	// Health and plates occupy the area up to 52 px above the bottom.
	Place(BoostBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f * Scale, -66.f * Scale), FVector2D(340.f * Scale, 5.f * Scale));
	Place(StartupLabel, FAnchors(0.5f, 0.78f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(360.f, 22.f));
	Place(StartupBar, FAnchors(0.5f, 0.82f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(320.f, 14.f));
	Place(ExitLabel, FAnchors(0.5f, 0.86f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(280.f, 22.f));
	Place(ExitBar, FAnchors(0.5f, 0.9f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(320.f, 14.f));
	Place(PromptLabel, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -118.f), FVector2D(520.f, 24.f));

	StartupBar->SetVisibility(ESlateVisibility::Collapsed);
	StartupLabel->SetVisibility(ESlateVisibility::Collapsed);
	ExitBar->SetVisibility(ESlateVisibility::Collapsed);
	ExitLabel->SetVisibility(ESlateVisibility::Collapsed);
}

UProgressBar* USkyburnProtocolShipHUDWidget::MakeBar(const FName& Name, const FLinearColor& Fill)
{
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
	Bar->SetPercent(1.f);
	Bar->SetFillColorAndOpacity(Fill);
	return Bar;
}

UTextBlock* USkyburnProtocolShipHUDWidget::MakeLabel(const FName& Name, const FString& Text, int32 Size)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Label->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = Size;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	return Label;
}

void USkyburnProtocolShipHUDWidget::RefreshFromShip(const ASkyburnProtocolShipPawn* Ship)
{
	if (!Ship)
	{
		if (BoostBar) { BoostBar->SetVisibility(ESlateVisibility::Collapsed); }
		return;
	}
	if (BoostBar)
	{
		const APlayerController* PC = GetOwningPlayer();
		const bool bPiloting = PC && PC->GetPawn() == Ship && Ship->HasPilot() && Ship->GetActiveSeatIndex() == 0;
		BoostBar->SetVisibility(bPiloting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		const float Fraction = Ship->GetBoostFraction();
		BoostBar->SetPercent(Fraction);
		BoostBar->SetRenderOpacity(Ship->IsBoostDepleted() ? 0.65f : 1.f);
	}

	if (Compass)
	{
		const float Yaw = Ship->GetController() ? Ship->GetControlRotation().Yaw : Ship->GetActorRotation().Yaw;
		Compass->SetHeadingYaw(Yaw);
	}
	if (ShipLabel)
	{
		ShipLabel->SetText(Ship->GetShipDisplayName());
	}
	if (HullBar)
	{
		HullBar->SetPercent(Ship->GetHullPercent());
	}
	if (ShieldBar)
	{
		const float ShieldPct = Ship->GetShieldPercent();
		ShieldBar->SetPercent(ShieldPct);
		ShieldBar->SetVisibility(Ship->GetMaxShield() > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	const bool bStarting = Ship->IsEngineStarting() || (!Ship->AreEnginesReady() && Ship->GetEngineStartupProgress() > 0.f);
	if (StartupBar && StartupLabel)
	{
		StartupBar->SetPercent(Ship->GetEngineStartupProgress());
		const ESlateVisibility Vis = (!Ship->AreEnginesReady()) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		StartupBar->SetVisibility(Vis);
		StartupLabel->SetVisibility(Vis);
		StartupLabel->SetText(FText::FromString(bStarting ? TEXT("Starting engines") : TEXT("Hold F to start engines")));
	}

	const bool bExit = Ship->IsExitHoldActive();
	if (ExitBar && ExitLabel)
	{
		ExitBar->SetPercent(Ship->GetExitHoldProgress());
		ExitBar->SetVisibility(bExit ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		ExitLabel->SetVisibility(bExit ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		ExitLabel->SetText(FText::FromString(Ship->IsLanded() ? TEXT("Leaving ship") : TEXT("Bailing out")));
	}

	if (PromptLabel)
	{
		const bool bStartupPrompt = Ship->HasPilot() && !Ship->AreEnginesReady();
		PromptLabel->SetText(bStartupPrompt ? FText::GetEmpty() : Ship->GetFlightPrompt());
	}
}
