// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/SkyburnProtocolHUDWidget.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "UI/SkyburnProtocolCompassWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Combat/SkyburnProtocolWeaponComponent.h"
#include "AbilitySystemComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "World/SkyburnProtocolEventManager.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void USkyburnProtocolHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void USkyburnProtocolHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindBanner();
}

void USkyburnProtocolHUDWidget::BindBanner()
{
	if (bBannerBound)
	{
		return;
	}
	if (ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		GS->OnEventBanner.AddDynamic(this, &USkyburnProtocolHUDWidget::HandleBanner);
		bBannerBound = true;
	}
}

void USkyburnProtocolHUDWidget::HandleBanner(const FText& Message)
{
	SetBanner(Message);
}

void USkyburnProtocolHUDWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	HealthBar = MakeBar(TEXT("HealthBar"), FLinearColor(0.96f, 0.96f, 0.94f));
	MinimapRim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MinimapRim"));
	Minimap = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Minimap"));
	MinimapFace = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MinimapFace"));
	MinimapPlayer = MakeLabel(TEXT("MinimapPlayer"), TEXT("^"), 16);
	MinimapPlayer->SetJustification(ETextJustify::Center);
	MinimapPlayer->SetText(FText::FromString(TEXT("▲")));
	MinimapPlayer->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 1.f)));
	MinimapLabel = MakeLabel(TEXT("MinimapLabel"), TEXT(""), 12);
	MinimapLabel->SetJustification(ETextJustify::Center);
	Compass = WidgetTree->ConstructWidget<USkyburnProtocolCompassWidget>(USkyburnProtocolCompassWidget::StaticClass(), TEXT("Compass"));
	BannerLabel = MakeLabel(TEXT("Banner"), TEXT(""), 22);
	HitmarkerLabel = MakeLabel(TEXT("Hitmarker"), TEXT(""), 28);
	PromptLabel = MakeLabel(TEXT("Prompt"), TEXT(""), 16);
	AmmoLabel = MakeLabel(TEXT("Ammo"), TEXT(""), 14);
	DebugLabel = MakeLabel(TEXT("Debug"), TEXT(""), 14);
	DebugLabel->SetVisibility(ESlateVisibility::Collapsed);

	HotbarBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HotbarBox"));
	HotbarSlots.Reset();
	HotbarFrames.Reset();
	HotbarIcons.Reset();
	HotbarCounts.Reset();
	HotbarLockMarks.Reset();
	for (int32 i = 0; i < SkyburnProtocolConstants::HotbarSize; ++i)
	{
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("HotbarFrame%d"), i + 1));
		FSlateBrush FrameBrush;
		FrameBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		FrameBrush.TintColor = FSlateColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.72f));
		FrameBrush.OutlineSettings.CornerRadii = FVector4(3.f, 3.f, 3.f, 3.f);
		FrameBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		FrameBrush.OutlineSettings.Width = 1.5f;
		FrameBrush.OutlineSettings.Color = FLinearColor(0.92f, 0.93f, 0.95f, 0.85f);
		Frame->SetBrush(FrameBrush);
		Frame->SetPadding(FMargin(4.f));

		UCanvasPanel* SlotCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *FString::Printf(TEXT("HotbarCanvas%d"), i + 1));
		Frame->SetContent(SlotCanvas);
			Frame->SetClipping(EWidgetClipping::ClipToBounds);

		// No slot numbers on the hotbar.
		UTextBlock* Number = MakeLabel(*FString::Printf(TEXT("HotbarNum%d"), i + 1), TEXT(""), 10);
		Number->SetVisibility(ESlateVisibility::Collapsed);
		Number->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.86f, 0.88f, 0.9f)));
		if (UCanvasPanelSlot* NumSlot = SlotCanvas->AddChildToCanvas(Number))
		{
			NumSlot->SetPosition(FVector2D(2.f, 1.f));
			NumSlot->SetSize(FVector2D(16.f, 14.f));
		}

		UTextBlock* Icon = MakeLabel(*FString::Printf(TEXT("HotbarIcon%d"), i + 1), TEXT(""), 16);
		Icon->SetJustification(ETextJustify::Center);
		if (UCanvasPanelSlot* IconSlot = SlotCanvas->AddChildToCanvas(Icon))
		{
			IconSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			IconSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			IconSlot->SetSize(FVector2D(40.f, 22.f));
		}

		UTextBlock* Count = MakeLabel(*FString::Printf(TEXT("HotbarCount%d"), i + 1), TEXT(""), 10);
		Count->SetJustification(ETextJustify::Right);
		if (UCanvasPanelSlot* CountSlot = SlotCanvas->AddChildToCanvas(Count))
		{
			CountSlot->SetAnchors(FAnchors(1.f, 1.f));
			CountSlot->SetAlignment(FVector2D(1.f, 1.f));
			CountSlot->SetPosition(FVector2D(-2.f, -1.f));
			CountSlot->SetSize(FVector2D(22.f, 14.f));
		}

		HotbarFrames.Add(Frame);
		HotbarIcons.Add(Icon);
		HotbarCounts.Add(Count);
			// Locked-slot X: two thin diagonal lines spanning the whole square, corner to corner.
			for (int32 Line = 0; Line < 2; ++Line)
			{
				UImage* XLine = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("HotbarLockX%d_%d"), i + 1, Line));
				XLine->SetColorAndOpacity(FLinearColor(0.62f, 0.62f, 0.64f, 0.5f));
				XLine->SetVisibility(ESlateVisibility::Collapsed);
				XLine->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
				if (UCanvasPanelSlot* XSlot = SlotCanvas->AddChildToCanvas(XLine))
				{
					XSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
					XSlot->SetOffsets(FMargin(0.f));
				}
				if (Line == 0) { HotbarLockX1.Add(XLine); } else { HotbarLockX2.Add(XLine); }
			}
		HotbarSlots.Add(Number);
		if (UHorizontalBoxSlot* HotbarSlot = HotbarBox->AddChildToHorizontalBox(Frame))
		{
			HotbarSlot->SetPadding(FMargin(4.f, 0.f));
			HotbarSlot->SetHorizontalAlignment(HAlign_Center);
			HotbarSlot->SetVerticalAlignment(VAlign_Bottom);
		}
	}

	PlateUseBar = MakeBar(TEXT("PlateUseBar"), FLinearColor(0.96f, 0.97f, 1.f));
	PlateUseBar->SetVisibility(ESlateVisibility::Collapsed);
	WaypointWorldLabel = MakeLabel(TEXT("WaypointWorld"), TEXT(""), 14);
	WaypointWorldLabel->SetJustification(ETextJustify::Center);
	WaypointWorldLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.9f, 1.f)));
	WaypointWorldLabel->SetVisibility(ESlateVisibility::Collapsed);
	WaypointToastLabel = MakeLabel(TEXT("WaypointToast"), TEXT(""), 16);
	WaypointToastLabel->SetJustification(ETextJustify::Center);
	WaypointToastLabel->SetVisibility(ESlateVisibility::Collapsed);
	MinimapWaypoint = MakeLabel(TEXT("MinimapWaypoint"), TEXT("◆"), 12);
	MinimapWaypoint->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.9f, 1.f)));
	MinimapWaypoint->SetVisibility(ESlateVisibility::Collapsed);
	EventBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EventBanner"));
	EventBanner->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.82f));
	EventBannerLabel = MakeLabel(TEXT("EventBannerLabel"), TEXT(""), 22);
	EventBannerLabel->SetJustification(ETextJustify::Center);
	EventBanner->SetContent(EventBannerLabel);
	EventBanner->SetVisibility(ESlateVisibility::Collapsed);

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

	const float Scale = HudScale();
	const float BarWidth = 340.f * Scale;
	const float HealthHeight = 12.f * Scale;
	const float ShieldHeight = 8.f * Scale;
	const float Gap = 4.f * Scale;
	const float Left = 28.f * Scale;
	const float Bottom = 28.f * Scale;
	const float ShieldGap = 4.f * Scale;
	const float ShieldWidth = (BarWidth - ShieldGap * 3.f) / 4.f;

	UBorder* VitalsBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("VitalsBack"));
	VitalsBack->SetBrushColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.55f));
	Place(VitalsBack, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(Left - 8.f * Scale, -(Bottom - 8.f * Scale)), FVector2D(BarWidth + 16.f * Scale, HealthHeight + ShieldHeight + Gap + 16.f * Scale));
	Place(HealthBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(Left, -Bottom), FVector2D(BarWidth, HealthHeight));

	ShieldBars.Reset();
	for (int32 i = 0; i < SkyburnProtocolConstants::MaxShieldBars; ++i)
	{
		UProgressBar* Bar = MakeBar(*FString::Printf(TEXT("ShieldBar%d"), i), FLinearColor(0.96f, 0.97f, 1.f));
		FProgressBarStyle ShieldStyle = Bar->GetWidgetStyle();
		ShieldStyle.BackgroundImage.TintColor = FSlateColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.82f));
		ShieldStyle.BackgroundImage.OutlineSettings.Width = 2.f;
		ShieldStyle.BackgroundImage.OutlineSettings.Color = FLinearColor(0.98f, 0.99f, 1.f, 1.f);
		Bar->SetWidgetStyle(ShieldStyle);
		Bar->SetPercent(0.f);
		Bar->SetVisibility(ESlateVisibility::Collapsed);
		ShieldBars.Add(Bar);
		const float ShieldX = Left + i * (ShieldWidth + ShieldGap);
		const float ShieldY = -(Bottom + HealthHeight + Gap);
		Place(Bar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(ShieldX, ShieldY), FVector2D(ShieldWidth, ShieldHeight));
	}

	const float MapSize = 270.f * Scale;
	const float MapMargin = 24.f * Scale;
	const float Rim = 3.f * Scale;
	ApplyMinimapShape(MapSize);
	Place(MinimapRim, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-MapMargin, MapMargin), FVector2D(MapSize, MapSize));
	Place(Minimap, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-(MapMargin + Rim), MapMargin + Rim), FVector2D(MapSize - Rim * 2.f, MapSize - Rim * 2.f));
	if (Minimap)
	{
		Minimap->SetContent(MinimapFace);
		Minimap->SetClipping(EWidgetClipping::ClipToBounds);
	}
	BuildMinimapFace(MapSize - Rim * 2.f);
	Place(MinimapPlayer, FAnchors(1.f, 0.f), FVector2D(0.5f, 0.5f), FVector2D(-(MapMargin + MapSize * 0.5f), MapMargin + MapSize * 0.5f), FVector2D(18.f * Scale, 18.f * Scale));
	Place(MinimapLabel, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-MapMargin, MapMargin + MapSize + 4.f * Scale), FVector2D(MapSize, 18.f * Scale));
	Place(Compass, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 10.f), FVector2D(600.f * Scale, 64.f * Scale));
	Place(BannerLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 78.f * Scale), FVector2D(520.f, 36.f));
	Place(EventBanner, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 86.f * Scale), FVector2D(560.f * Scale, 52.f * Scale));
	Place(WaypointToastLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 146.f * Scale), FVector2D(420.f, 24.f));
	// Slot 1 (primary) is 3x the base square wide, slot 2 (secondary) is half of that, gear slots 3-6 are 1.2x squares.
	const float HotbarBase = 60.f * Scale;
	const float HotbarSlotH = HotbarBase;
	const float HotbarGear = HotbarBase * 1.2f;
	const float HotbarPad = 8.f * Scale;
	const float HotbarWidth = HotbarBase * 3.f + HotbarBase * 1.5f + HotbarGear * 4.f + HotbarPad * 5.f;
	const float HotbarKeyRow = 16.f * Scale;
	Place(HotbarBox, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-28.f * Scale, -28.f * Scale + HotbarKeyRow), FVector2D(HotbarWidth, HotbarGear + HotbarKeyRow));
	for (int32 i = 0; i < HotbarFrames.Num(); ++i)
	{
		if (!HotbarFrames[i])
		{
			continue;
		}
		const float W = (i == 0) ? HotbarBase * 3.f : (i == 1) ? HotbarBase * 1.5f : HotbarGear;
		const float H = HotbarGear; // slots 1-2 same height as gear slots 3-6
		UWidget* FrameWidget = HotbarFrames[i];
		if (UHorizontalBoxSlot* FrameSlot = Cast<UHorizontalBoxSlot>(FrameWidget->Slot))
		{
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("HotbarSize%d"), i + 1));
			FrameSlot->SetHorizontalAlignment(HAlign_Fill);
			FrameSlot->SetVerticalAlignment(VAlign_Bottom);
			HotbarBox->RemoveChild(FrameWidget);
			Box->SetWidthOverride(W);
			Box->SetHeightOverride(H);
			UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), *FString::Printf(TEXT("HotbarColumn%d"), i + 1));
			if (UVerticalBoxSlot* FrameInColumn = Column->AddChildToVerticalBox(FrameWidget))
			{
				FrameInColumn->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				FrameInColumn->SetHorizontalAlignment(HAlign_Fill);
			}
			UTextBlock* KeyLabel = MakeLabel(*FString::Printf(TEXT("HotbarKey%d"), i + 1), FString::Printf(TEXT("%d"), i + 1), 9);
			KeyLabel->SetJustification(ETextJustify::Center);
			KeyLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.86f, 0.88f, 0.8f)));
			if (UVerticalBoxSlot* KeySlot = Column->AddChildToVerticalBox(KeyLabel))
			{
				KeySlot->SetHorizontalAlignment(HAlign_Center);
				KeySlot->SetPadding(FMargin(0.f, 2.f * Scale, 0.f, 0.f));
			}
			Box->AddChild(Column);
			HotbarKeyLabels.Add(KeyLabel);
			HotbarBox->InsertChildAt(i, Box);
			if (UHorizontalBoxSlot* BoxSlot = Cast<UHorizontalBoxSlot>(Box->Slot))
			{
				BoxSlot->SetPadding(FMargin(HotbarPad * 0.5f, 0.f));
				BoxSlot->SetHorizontalAlignment(HAlign_Fill);
				BoxSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}
		if (HotbarIcons.IsValidIndex(i) && HotbarIcons[i])
		{
			if (UCanvasPanelSlot* IconSlot = Cast<UCanvasPanelSlot>(HotbarIcons[i]->Slot))
			{
				IconSlot->SetSize(FVector2D(W - 10.f * Scale, H - 12.f * Scale));
			}
		}
	}
	Place(MinimapWaypoint, FAnchors(1.f, 0.f), FVector2D(0.5f, 0.5f), FVector2D(-(MapMargin + MapSize * 0.5f), MapMargin + MapSize * 0.5f), FVector2D(16.f * Scale, 16.f * Scale));
	Place(HitmarkerLabel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(40.f, 40.f));
	Place(PromptLabel, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -80.f), FVector2D(360.f, 28.f));
	Place(PlateUseBar, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -112.f), FVector2D(180.f * Scale, 8.f * Scale));
	Place(WaypointWorldLabel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, -80.f), FVector2D(120.f, 36.f));
	Place(AmmoLabel, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-28.f * Scale, -100.f * Scale), FVector2D(160.f, 22.f));
	Place(DebugLabel, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 24.f), FVector2D(280.f, 120.f));
}

void USkyburnProtocolHUDWidget::ApplyMinimapShape(float MapSize)
{
	auto Paint = [this, MapSize](UBorder* Border, const FLinearColor& Fill, const FLinearColor& RimColor, float RimWidth)
	{
		if (!Border)
		{
			return;
		}
		FSlateBrush Brush;
		Brush.DrawAs = bCircularMinimap ? ESlateBrushDrawType::RoundedBox : ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(Fill);
		const float Radius = bCircularMinimap ? MapSize * 0.5f : 0.f;
		Brush.OutlineSettings.CornerRadii = FVector4(Radius, Radius, Radius, Radius);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.Width = RimWidth;
		Brush.OutlineSettings.Color = RimColor;
		Border->SetBrush(Brush);
		Border->SetBrushColor(Fill);
	};

	Paint(MinimapRim, FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor(1.f, 1.f, 1.f, 0.25f), 1.f);
	Paint(Minimap, FLinearColor(0.02f, 0.03f, 0.04f, 0.18f), FLinearColor(1.f, 1.f, 1.f, 0.15f), 1.f);
}

void USkyburnProtocolHUDWidget::BuildMinimapFace(float FaceSize)
{
	if (!MinimapFace || !WidgetTree)
	{
		return;
	}

	auto AddMark = [this, FaceSize](const TCHAR* Name, const TCHAR* Text, const FVector2D& Normalized, const FLinearColor& Color)
	{
		UTextBlock* Mark = MakeLabel(Name, Text, 11);
		Mark->SetJustification(ETextJustify::Center);
		Mark->SetColorAndOpacity(FSlateColor(Color));
		if (UCanvasPanelSlot* MarkSlot = MinimapFace->AddChildToCanvas(Mark))
		{
			MarkSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			MarkSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			MarkSlot->SetPosition(FVector2D(Normalized.X * FaceSize * 0.32f, Normalized.Y * FaceSize * 0.32f));
			MarkSlot->SetSize(FVector2D(28.f, 16.f));
		}
	};

	auto AddDot = [this, FaceSize](const TCHAR* Name, const FVector2D& Normalized, const FLinearColor& Color)
	{
		UBorder* Dot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		Dot->SetBrushColor(Color);
		if (UCanvasPanelSlot* DotSlot = MinimapFace->AddChildToCanvas(Dot))
		{
			DotSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			DotSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			DotSlot->SetPosition(FVector2D(Normalized.X * FaceSize * 0.32f, Normalized.Y * FaceSize * 0.32f));
			DotSlot->SetSize(FVector2D(7.f, 7.f));
		}
	};
	AddDot(TEXT("MapRoad"), FVector2D(0.f, 0.f), FLinearColor(0.55f, 0.56f, 0.58f, 0.9f));
	AddDot(TEXT("MapHangar"), FVector2D(0.35f, 0.f), FLinearColor(0.25f, 0.55f, 0.95f, 1.f));
	AddDot(TEXT("MapCasino"), FVector2D(0.45f, 0.28f), FLinearColor(0.15f, 0.15f, 0.16f, 1.f));
	MinimapFace->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

float USkyburnProtocolHUDWidget::HudScale() const
{
	const FVector2D Viewport = UWidgetLayoutLibrary::GetViewportSize(this);
	if (Viewport.Y > 1.f)
	{
		return FMath::Clamp(Viewport.Y / 1080.f, 0.65f, 2.f);
	}
	return 1.f;
}

UProgressBar* USkyburnProtocolHUDWidget::MakeBar(const FName& Name, const FLinearColor& Fill)
{
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
	Bar->SetPercent(1.f);
	Bar->SetFillColorAndOpacity(Fill);

	FProgressBarStyle Style = Bar->GetWidgetStyle();
	const FVector4 Radius(3.f, 3.f, 3.f, 3.f);
	Style.BackgroundImage.DrawAs = ESlateBrushDrawType::RoundedBox;
	Style.BackgroundImage.TintColor = FSlateColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.55f));
	Style.BackgroundImage.OutlineSettings.CornerRadii = Radius;
	Style.BackgroundImage.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Style.FillImage.DrawAs = ESlateBrushDrawType::RoundedBox;
	Style.FillImage.TintColor = FSlateColor(Fill);
	Style.FillImage.OutlineSettings.CornerRadii = Radius;
	Style.FillImage.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Bar->SetWidgetStyle(Style);
	return Bar;
}

UTextBlock* USkyburnProtocolHUDWidget::MakeLabel(const FName& Name, const FString& Text, int32 Size)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Label->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = Size;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	return Label;
}

void USkyburnProtocolHUDWidget::RefreshFromPawn(APawn* Pawn)
{
	if (!Pawn)
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = USkyburnProtocolCombatLibrary::GetASC(Pawn))
	{
		if (const USkyburnProtocolAttributeSet* Attr = ASC->GetSet<USkyburnProtocolAttributeSet>())
		{
			if (HealthBar)
			{
				HealthBar->SetPercent(Attr->GetHealth() / SkyburnProtocolConstants::MaxHealth);
			}

			const int32 Bars = FMath::Clamp(FMath::RoundToInt(Attr->GetShieldTier()), 0, SkyburnProtocolConstants::MaxShieldBars);
			if (ShieldFade.Num() != ShieldBars.Num())
			{
				ShieldFade.Init(0.f, ShieldBars.Num());
			}
			const float Scale = HudScale();
			const float BarWidth = 340.f * Scale;
			const float ShieldGap = 4.f * Scale;
			const float Left = 28.f * Scale;
			const float ShieldWidth = Bars > 0 ? (BarWidth - ShieldGap * FMath::Max(0, Bars - 1)) / static_cast<float>(Bars) : 0.f;
			for (int32 i = 0; i < ShieldBars.Num(); ++i)
			{
				if (!ShieldBars[i])
				{
					continue;
				}
				const bool bShow = i < Bars;
				const float TargetFade = bShow ? 1.f : 0.f;
				ShieldFade[i] = FMath::FInterpConstantTo(ShieldFade[i], TargetFade, 0.016f, 1.f / 0.2f);
				ShieldBars[i]->SetRenderOpacity(ShieldFade[i]);
				ShieldBars[i]->SetVisibility(ShieldFade[i] > 0.02f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
				if (bShow)
				{
					if (UCanvasPanelSlot* ShieldSlot = Cast<UCanvasPanelSlot>(ShieldBars[i]->Slot))
					{
						ShieldSlot->SetPosition(FVector2D(Left + i * (ShieldWidth + ShieldGap), ShieldSlot->GetPosition().Y));
						ShieldSlot->SetSize(FVector2D(ShieldWidth, ShieldSlot->GetSize().Y));
					}
					const float Start = i * SkyburnProtocolConstants::ShieldPerBar;
					const float Fill = FMath::Clamp((Attr->GetShield() - Start) / SkyburnProtocolConstants::ShieldPerBar, 0.f, 1.f);
					ShieldBars[i]->SetPercent(Fill);
				}
			}
			LastShieldBars = Bars;
		}
	}

	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Pawn))
	{
		if (UInventoryComponent* Inv = Character->GetInventory())
		{
			const int32 Active = Inv->GetActiveHotbarIndex();
			const int32 Unlocked = Inv->GetUnlockedHotbarSlots();
			for (int32 i = 0; i < HotbarFrames.Num(); ++i)
			{
				const bool bShow = true; // gear slots 3-6 always visible, even when empty or locked
				const bool bLockedGear = i >= 2 && i >= Unlocked;
				if (HotbarFrames[i])
				{
					HotbarFrames[i]->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
					if (UWidget* ColumnWidget = HotbarFrames[i]->GetParent())
					{
						if (UWidget* SizeWidget = ColumnWidget->GetParent())
						{
							SizeWidget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
						}
					}
					FSlateBrush FrameBrush;
					FrameBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
					FrameBrush.TintColor = FSlateColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.72f));
					FrameBrush.OutlineSettings.CornerRadii = FVector4(3.f, 3.f, 3.f, 3.f);
					FrameBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
					FrameBrush.OutlineSettings.Width = (i == Active) ? 2.5f : 1.5f;
					FrameBrush.OutlineSettings.Color = (i == Active) ? FLinearColor(1.f, 0.82f, 0.15f, 1.f) : FLinearColor(0.92f, 0.93f, 0.95f, 0.85f);
					if (bLockedGear)
					{
						FrameBrush.TintColor = FSlateColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.35f));
						FrameBrush.OutlineSettings.Color = FLinearColor(0.55f, 0.56f, 0.58f, 0.35f);
					}
					HotbarFrames[i]->SetBrush(FrameBrush);
				}
				const FSkyburnProtocolItemStack HotbarItem = Inv->GetHotbarSlot(i);
				FString Icon;
				if (HotbarItem.IsValid())
				{
					const FString Id = HotbarItem.ItemId.ToString();
					if (Id.StartsWith(TEXT("gun-1")) || Id.StartsWith(TEXT("gun-5"))) Icon = TEXT("PISTOL");
					else if (Id.StartsWith(TEXT("gun-"))) Icon = TEXT("RIFLE");
					else if (Id == TEXT("plate") || Id == TEXT("cell")) Icon = TEXT("PLATE");
					else if (Id == TEXT("medkit")) Icon = TEXT("MED");
					else if (Id == TEXT("ammo")) Icon = TEXT("AMMO");
					else Icon = TEXT("GEAR");
				}
				if (HotbarIcons.IsValidIndex(i) && HotbarIcons[i])
				{
					if (bLockedGear)
					{
						HotbarIcons[i]->SetText(FText::GetEmpty());
						HotbarIcons[i]->SetColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.62f, 0.45f)));
					}
					else
					{
						HotbarIcons[i]->SetText(FText::FromString(Icon));
						HotbarIcons[i]->SetColorAndOpacity(FSlateColor(FLinearColor::White));
					}
				}
				if (HotbarLockX1.IsValidIndex(i) && HotbarLockX2.IsValidIndex(i) && HotbarLockX1[i] && HotbarLockX2[i])
					{
						const ESlateVisibility XVis = bLockedGear ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
						HotbarLockX1[i]->SetVisibility(XVis);
						HotbarLockX2[i]->SetVisibility(XVis);
						if (bLockedGear)
						{
							// Use the slot's actual geometry so the X fits at any resolution / DPI.
							FVector2D SlotSize = HotbarFrames[i] ? FVector2D(HotbarFrames[i]->GetCachedGeometry().GetLocalSize()) : FVector2D::ZeroVector;
							if (SlotSize.X < 4.f || SlotSize.Y < 4.f)
							{
								SlotSize = FVector2D(72.f * HudScale(), 72.f * HudScale());
							}
							const float Inset = 4.f;
							const float InnerW = FMath::Max(2.f, SlotSize.X - 2.f * Inset);
							const float InnerH = FMath::Max(2.f, SlotSize.Y - 2.f * Inset);
							const float Len = FMath::Sqrt(InnerW * InnerW + InnerH * InnerH);
							const float Angle = FMath::RadiansToDegrees(FMath::Atan2(InnerH, InnerW));
							const float Thick = 2.f;
							UImage* Lines[2] = { HotbarLockX1[i], HotbarLockX2[i] };
							for (int32 L = 0; L < 2; ++L)
							{
								if (UCanvasPanelSlot* XS = Cast<UCanvasPanelSlot>(Lines[L]->Slot))
								{
									XS->SetAnchors(FAnchors(0.5f, 0.5f));
									XS->SetAlignment(FVector2D(0.5f, 0.5f));
									XS->SetPosition(FVector2D::ZeroVector);
									XS->SetSize(FVector2D(Len, Thick));
								}
								Lines[L]->SetRenderTransformAngle(L == 0 ? Angle : -Angle);
								Lines[L]->SetClipping(EWidgetClipping::Inherit);
								Lines[L]->SetColorAndOpacity(FLinearColor(0.62f, 0.62f, 0.64f, 0.5f));
							}
						}
					}
					if (HotbarCounts.IsValidIndex(i) && HotbarCounts[i])
				{
					const bool bStack = HotbarItem.IsValid() && HotbarItem.Quantity > 1;
					FText CountText = bStack ? FText::AsNumber(HotbarItem.Quantity) : FText::GetEmpty();
					if (i == Active && i <= 1 && HotbarItem.IsValid())
					{
						if (const USkyburnProtocolWeaponComponent* Weapon = Character->FindComponentByClass<USkyburnProtocolWeaponComponent>())
						{
							CountText = FText::AsNumber(Weapon->GetMagazineAmmo());
						}
					}
					HotbarCounts[i]->SetText(CountText);
				}
				if (HotbarLockMarks.IsValidIndex(i) && HotbarLockMarks[i])
				{
					HotbarLockMarks[i]->SetVisibility(bLocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
				}
				if (bLocked && HotbarIcons.IsValidIndex(i) && HotbarIcons[i])
				{
					HotbarIcons[i]->SetText(FText::GetEmpty());
				}
			}
		}

		if (PromptLabel)
		{
			FString Prompt = Character->GetInteractPrompt().ToString();
			Prompt.TrimStartAndEndInline();
			if (Prompt.StartsWith(TEXT("Hold ")))
			{
				// Prompt already names the key, e.g. "Hold E Enter".
				PromptLabel->SetText(FText::FromString(Prompt));
			}
			else
			{
				if (Prompt.StartsWith(TEXT("E ")) || Prompt.StartsWith(TEXT("E\t")))
				{
					Prompt.RightChopInline(1);
					Prompt.TrimStartAndEndInline();
				}
				PromptLabel->SetText(Prompt.IsEmpty() ? FText::GetEmpty() : FText::FromString(FString::Printf(TEXT("E  %s"), *Prompt)));
			}
		}

		if (AmmoLabel && Character->GetWeapon() && Character->GetWeapon()->HasGun())
		{
			AmmoLabel->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),
				Character->GetWeapon()->GetMagazineAmmo(), Character->GetWeapon()->GetReserveAmmo())));
		}
		else if (AmmoLabel)
		{
			AmmoLabel->SetText(FText::GetEmpty());
		}

		if (Compass)
		{
			Compass->SetHeadingYaw(Pawn->GetControlRotation().Yaw);
		}

		if (PlateUseBar)
		{
			const float PlateProgress = Character->GetPlateUseProgress();
			PlateUseBar->SetVisibility(PlateProgress > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			PlateUseBar->SetPercent(PlateProgress);
		}

		ASkyburnProtocolPlayerController* WaypointPC = Cast<ASkyburnProtocolPlayerController>(Pawn->GetController());
		const bool bWaypoint = WaypointPC && WaypointPC->HasWorldPing();
		if (Compass)
		{
			if (bWaypoint)
			{
				const FVector To = WaypointPC->GetWorldPing() - Pawn->GetActorLocation();
				const float Bearing = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
				const float Relative = FMath::FindDeltaAngleDegrees(Pawn->GetControlRotation().Yaw, Bearing);
				const bool bClamped = FMath::Abs(Relative) > 90.f;
				Compass->SetWaypointMarker(true, Relative, To.Size() / 100.f, bClamped);
			}
			else
			{
				Compass->SetWaypointMarker(false, 0.f, 0.f, false);
			}
		}
		if (WaypointWorldLabel)
		{
			if (bWaypoint && WaypointPC)
			{
				const float Meters = FVector::Dist(Pawn->GetActorLocation(), WaypointPC->GetWorldPing()) / 100.f;
				const float Fade = FMath::Clamp((Meters - 5.f) / 8.f, 0.15f, 1.f);
				WaypointWorldLabel->SetText(FText::FromString(FString::Printf(TEXT("◆\n%.0f m"), Meters)));
				WaypointWorldLabel->SetRenderOpacity(Fade);
				WaypointWorldLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
				FVector2D Screen;
				if (WaypointPC->ProjectWorldLocationToScreen(WaypointPC->GetWorldPing() + FVector(0.f, 0.f, 180.f), Screen))
				{
					if (UCanvasPanelSlot* WaySlot = Cast<UCanvasPanelSlot>(WaypointWorldLabel->Slot))
					{
						WaySlot->SetAnchors(FAnchors(0.f, 0.f));
						WaySlot->SetAlignment(FVector2D(0.5f, 1.f));
						WaySlot->SetPosition(Screen);
					}
				}
			}
			else
			{
				WaypointWorldLabel->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		if (MinimapWaypoint)
		{
			MinimapWaypoint->SetVisibility(bWaypoint ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (WaypointPC)
		{
			const FString Toast = WaypointPC->ConsumeWaypointToast();
			if (!Toast.IsEmpty() && WaypointToastLabel)
			{
				WaypointToastLabel->SetText(FText::FromString(Toast));
				WaypointToastLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
				WaypointToastTime = 2.2f;
			}
		}
		if (MinimapFace)
		{
			// Face the direction of travel: rotate the map so up is where the player looks.
			MinimapFace->SetRenderTransformAngle(-USkyburnProtocolCompassWidget::HeadingFromYaw(Pawn->GetControlRotation().Yaw));
		}
	}

	if (MinimapLabel)
	{
		if (const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
		{
			if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake)
			{
				const int32 Seconds = FMath::CeilToInt(GS->GetRaidTimeRemaining());
				MinimapLabel->SetText(FText::FromString(FString::Printf(TEXT("Ashwake  %d:%02d"), Seconds / 60, Seconds % 60)));
			}
			else if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Homestead)
			{
				MinimapLabel->SetText(FText::FromString(TEXT("Homestead")));
			}
			else
			{
				MinimapLabel->SetText(FText::FromString(TEXT("Haven")));
			}
		}
	}
}

void USkyburnProtocolHUDWidget::FlashHitmarker(bool bKill, bool bHeadshot)
{
	HitmarkerTime = 0.18f;
	if (HitmarkerLabel)
	{
		HitmarkerLabel->SetText(FText::FromString(TEXT("+")));
		const bool bRed = bKill || bHeadshot;
		HitmarkerLabel->SetColorAndOpacity(FSlateColor(bRed ? FLinearColor(0.9f, 0.15f, 0.12f) : FLinearColor::White));
	}
}

void USkyburnProtocolHUDWidget::SetBanner(const FText& Message)
{
	const USkyburnProtocolGameInstance* BannerGI = GetWorld() ? GetWorld()->GetGameInstance<USkyburnProtocolGameInstance>() : nullptr;
	if (!BannerGI || !BannerGI->bEventBannersEnabled)
	{
		return; // pop-up banners disabled
	}
	BannerTime = 3.f;
	if (BannerLabel)
	{
		BannerLabel->SetText(Message);
	}
}

void USkyburnProtocolHUDWidget::ToggleDebugOverlay()
{
	SetDebugOverlayVisible(!bDebugOverlayVisible);
}

void USkyburnProtocolHUDWidget::SetDebugOverlayVisible(bool bVisible)
{
	bDebugOverlayVisible = bVisible;
	if (DebugLabel)
	{
		DebugLabel->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void USkyburnProtocolHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	BindBanner();

	if (bDebugOverlayVisible && DebugLabel)
	{
		DebugSmoothedDelta = FMath::Lerp(DebugSmoothedDelta, InDeltaTime, 0.1f);
		const float FPS = DebugSmoothedDelta > KINDA_SMALL_NUMBER ? (1.f / DebugSmoothedDelta) : 0.f;
		const float FrameMs = DebugSmoothedDelta * 1000.f;
		const TCHAR* Budget = FrameMs > 16.67f ? TEXT("OVER 16.67 ms") : TEXT("within 16.67 ms");
		DebugLabel->SetText(FText::FromString(FString::Printf(
			TEXT("FPS  %.0f\nFrame  %.2f ms  %s\nstat unit\nstat gpu\nstat scenerendering"),
			FPS, FrameMs, Budget)));
	}

	if (HitmarkerTime > 0.f)
	{
		HitmarkerTime -= InDeltaTime;
		if (HitmarkerTime <= 0.f && HitmarkerLabel)
		{
			HitmarkerLabel->SetText(FText::GetEmpty());
		}
	}

	if (BannerTime > 0.f)
	{
		BannerTime -= InDeltaTime;
		if (BannerTime <= 0.f && BannerLabel)
		{
			BannerLabel->SetText(FText::GetEmpty());
		}
	}

	if (WaypointToastTime > 0.f)
	{
		WaypointToastTime -= InDeltaTime;
		if (WaypointToastTime <= 0.f && WaypointToastLabel)
		{
			WaypointToastLabel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (const ASkyburnProtocolEventManager* Events = ASkyburnProtocolEventManager::Get(this))
	{
		const USkyburnProtocolGameInstance* EventGI = GetWorld() ? GetWorld()->GetGameInstance<USkyburnProtocolGameInstance>() : nullptr;
		const bool bBannersOn = EventGI && EventGI->bEventBannersEnabled;
		if (bBannersOn && Events->IsEventActive() && EventBanner && ShownEventId != Events->GetActiveEventId() && !Events->GetActiveTitle().IsEmpty())
		{
			if (EventBannerLabel)
			{
				EventBannerLabel->SetText(Events->GetActiveTitle());
			}
			EventBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
			EventBannerTime = 4.f;
			ShownEventId = Events->GetActiveEventId();
		}
		if (!Events->IsEventActive())
		{
			ShownEventId = NAME_None;
		}
	}
	if (EventBannerTime > 0.f && EventBanner)
	{
		EventBannerTime -= InDeltaTime;
		const float Alpha = FMath::Clamp(EventBannerTime / 0.4f, 0.f, 1.f);
		EventBanner->SetRenderOpacity(EventBannerTime > 3.6f ? (4.f - EventBannerTime) / 0.4f : Alpha);
		if (EventBannerTime <= 0.f)
		{
			EventBanner->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
