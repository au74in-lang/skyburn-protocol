// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/SkyburnProtocolCompassWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"

void USkyburnProtocolCompassWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

float USkyburnProtocolCompassWidget::HudScale() const
{
	const FVector2D Viewport = UWidgetLayoutLibrary::GetViewportSize(this);
	if (Viewport.Y > 1.f)
	{
		return FMath::Clamp(Viewport.Y / 1080.f, 0.65f, 2.f);
	}
	return 1.f;
}

float USkyburnProtocolCompassWidget::HeadingFromYaw(float CameraYawDegrees)
{
	// Yaw 0 faces world +X, which the Haven spawn uses as its forward heading.
	return FMath::Fmod(CameraYawDegrees + 360.f, 360.f);
}

void USkyburnProtocolCompassWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	const float Scale = HudScale();
	TapeWidth = 600.f * Scale;

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CompassRoot"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* TapeBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CompassBack"));
	TapeBack->SetBrushColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.55f));
	if (UCanvasPanelSlot* BackSlot = RootCanvas->AddChildToCanvas(TapeBack))
	{
		BackSlot->SetAnchors(FAnchors(0.5f, 0.f));
		BackSlot->SetAlignment(FVector2D(0.5f, 0.f));
		BackSlot->SetPosition(FVector2D(0.f, 0.f));
		BackSlot->SetSize(FVector2D(TapeWidth, 46.f * Scale));
	}

	TapeCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CompassTape"));
	TapeCanvas->SetClipping(EWidgetClipping::ClipToBounds);
	if (UCanvasPanelSlot* TapeSlot = RootCanvas->AddChildToCanvas(TapeCanvas))
	{
		TapeSlot->SetAnchors(FAnchors(0.5f, 0.f));
		TapeSlot->SetAlignment(FVector2D(0.5f, 0.f));
		TapeSlot->SetPosition(FVector2D(0.f, 0.f));
		TapeSlot->SetSize(FVector2D(TapeWidth, 28.f * Scale));
	}

	CenterNotch = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CompassNotch"));
	CenterNotch->SetBrushColor(FLinearColor(0.95f, 0.86f, 0.45f, 0.95f));
	if (UCanvasPanelSlot* NotchSlot = RootCanvas->AddChildToCanvas(CenterNotch))
	{
		NotchSlot->SetAnchors(FAnchors(0.5f, 0.f));
		NotchSlot->SetAlignment(FVector2D(0.5f, 0.f));
		NotchSlot->SetPosition(FVector2D(0.f, 0.f));
		NotchSlot->SetSize(FVector2D(2.f * Scale, 10.f * Scale));
	}

	HeadingLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CompassHeading"));
	HeadingLabel->SetText(FText::FromString(TEXT("000")));
	HeadingLabel->SetJustification(ETextJustify::Center);
	FSlateFontInfo HeadingFont = HeadingLabel->GetFont();
	HeadingFont.Size = FMath::RoundToInt(12.f * Scale);
	HeadingLabel->SetFont(HeadingFont);
	HeadingLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.93f, 0.86f, 1.f)));
	if (UCanvasPanelSlot* HeadingSlot = RootCanvas->AddChildToCanvas(HeadingLabel))
	{
		HeadingSlot->SetAnchors(FAnchors(0.5f, 0.f));
		HeadingSlot->SetAlignment(FVector2D(0.5f, 0.f));
		HeadingSlot->SetPosition(FVector2D(0.f, 28.f * Scale));
		HeadingSlot->SetSize(FVector2D(64.f * Scale, 16.f * Scale));
	}

	TapeMarks.Reset();
	for (int32 Degree = 0; Degree < 360; Degree += 5)
	{
		const bool bMajor = (Degree % 15) == 0;
		UBorder* Tick = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("Tick%d"), Degree));
		Tick->SetBrushColor(FLinearColor(0.92f, 0.92f, 0.88f, bMajor ? 0.9f : 0.45f));
		if (UCanvasPanelSlot* TickSlot = TapeCanvas->AddChildToCanvas(Tick))
		{
			TickSlot->SetAnchors(FAnchors(0.f, 0.f));
			TickSlot->SetAlignment(FVector2D(0.5f, 0.f));
			TickSlot->SetSize(FVector2D(bMajor ? 2.f * Scale : 1.f * Scale, bMajor ? 8.f * Scale : 5.f * Scale));
		}
		TapeMarks.Add(Tick);

		if (!bMajor)
		{
			continue;
		}

		FString LabelText;
		switch (Degree)
		{
		case 0: LabelText = TEXT("N"); break;
		case 45: LabelText = TEXT("NE"); break;
		case 90: LabelText = TEXT("E"); break;
		case 135: LabelText = TEXT("SE"); break;
		case 180: LabelText = TEXT("S"); break;
		case 225: LabelText = TEXT("SW"); break;
		case 270: LabelText = TEXT("W"); break;
		case 315: LabelText = TEXT("NW"); break;
		default: LabelText = FString::FromInt(Degree); break;
		}

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("Mark%d"), Degree));
		Label->SetText(FText::FromString(LabelText));
		Label->SetJustification(ETextJustify::Center);
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = FMath::RoundToInt((Degree % 90 == 0 ? 13.f : 10.f) * Scale);
		Label->SetFont(Font);
		Label->SetColorAndOpacity(FSlateColor(Degree % 90 == 0 ? FLinearColor(0.98f, 0.94f, 0.78f) : FLinearColor(0.86f, 0.86f, 0.82f)));
		if (UCanvasPanelSlot* LabelSlot = TapeCanvas->AddChildToCanvas(Label))
		{
			LabelSlot->SetAnchors(FAnchors(0.f, 0.f));
			LabelSlot->SetAlignment(FVector2D(0.5f, 0.f));
			LabelSlot->SetPosition(FVector2D(0.f, 8.f * Scale));
			LabelSlot->SetSize(FVector2D(36.f * Scale, 16.f * Scale));
		}
		TapeMarks.Add(Label);
	}

	SetHeadingYaw(90.f);
}

void USkyburnProtocolCompassWidget::SetHeadingYaw(float CameraYawDegrees)
{
	if (!TapeCanvas)
	{
		return;
	}

	const float Scale = HudScale();
	TapeWidth = 600.f * Scale;
	const float Heading = HeadingFromYaw(CameraYawDegrees);
	const float PixelsPerDegree = TapeWidth / DegreesVisible;
	const float HalfWidth = TapeWidth * 0.5f;

	if (HeadingLabel)
	{
		HeadingLabel->SetText(FText::FromString(FString::Printf(TEXT("%03d"), FMath::RoundToInt(Heading) % 360)));
	}

	int32 MarkIndex = 0;
	for (int32 Degree = 0; Degree < 360 && MarkIndex < TapeMarks.Num(); Degree += 5)
	{
		float Delta = FMath::FindDeltaAngleDegrees(Heading, static_cast<float>(Degree));
		const float X = HalfWidth + Delta * PixelsPerDegree;
		const float Edge = FMath::Clamp(1.f - FMath::Abs(Delta) / (DegreesVisible * 0.5f), 0.f, 1.f);
		const float Fade = Edge * Edge;

		if (UWidget* Tick = TapeMarks[MarkIndex++])
		{
			if (UCanvasPanelSlot* TickSlot = Cast<UCanvasPanelSlot>(Tick->Slot))
			{
				TickSlot->SetPosition(FVector2D(X, 0.f));
			}
			Tick->SetRenderOpacity(Fade);
			Tick->SetVisibility(FMath::Abs(Delta) <= DegreesVisible * 0.5f + 8.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}

		if ((Degree % 15) != 0 || MarkIndex >= TapeMarks.Num())
		{
			continue;
		}
		if (UWidget* Label = TapeMarks[MarkIndex++])
		{
			if (UCanvasPanelSlot* LabelSlot = Cast<UCanvasPanelSlot>(Label->Slot))
			{
				LabelSlot->SetPosition(FVector2D(X, 8.f * Scale));
			}
			Label->SetRenderOpacity(Fade);
			Label->SetVisibility(FMath::Abs(Delta) <= DegreesVisible * 0.5f + 8.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}
