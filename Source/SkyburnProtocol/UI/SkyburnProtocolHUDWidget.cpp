// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/SkyburnProtocolHUDWidget.h"
#include "UI/SkyburnProtocolCompassWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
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
	MinimapPlayer->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.82f, 0.35f, 1.f)));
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
	for (int32 i = 0; i < SkyburnProtocolConstants::HotbarSize; ++i)
	{
		UTextBlock* SlotLabel = MakeLabel(*FString::Printf(TEXT("Hotbar%d"), i + 1), FString::Printf(TEXT("%d"), i + 1), 14);
		SlotLabel->SetJustification(ETextJustify::Center);
		SlotLabel->SetShadowOffset(FVector2D(1.f, 1.f));
		SlotLabel->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
		HotbarSlots.Add(SlotLabel);
		if (UHorizontalBoxSlot* HotbarSlot = HotbarBox->AddChildToHorizontalBox(SlotLabel))
		{
			HotbarSlot->SetPadding(FMargin(8.f, 2.f));
			HotbarSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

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
	Place(Compass, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 10.f), FVector2D(600.f * Scale, 46.f * Scale));
	Place(BannerLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 58.f * Scale), FVector2D(520.f, 36.f));
	UBorder* HotbarBack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HotbarBack"));
	HotbarBack->SetBrushColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.62f));
	Place(HotbarBack, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -18.f * Scale), FVector2D(440.f * Scale, 36.f * Scale));
	Place(HotbarBox, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -22.f * Scale), FVector2D(420.f * Scale, 28.f * Scale));
	Place(HitmarkerLabel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(40.f, 40.f));
	Place(PromptLabel, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -80.f), FVector2D(360.f, 28.f));
	Place(AmmoLabel, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-24.f, -210.f), FVector2D(160.f, 22.f));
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

	Paint(MinimapRim, FLinearColor(0.78f, 0.74f, 0.62f, 0.9f), FLinearColor(0.78f, 0.74f, 0.62f, 0.9f), 0.f);
	Paint(Minimap, FLinearColor(0.05f, 0.06f, 0.07f, 0.82f), FLinearColor(0.05f, 0.06f, 0.07f, 0.82f), 0.f);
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
	AddDot(TEXT("MapHangar"), FVector2D(0.35f, 0.f), FLinearColor(0.78f, 0.8f, 0.82f, 0.95f));
	AddDot(TEXT("MapCasino"), FVector2D(0.45f, 0.28f), FLinearColor(0.45f, 0.72f, 0.82f, 0.95f));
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
			for (int32 i = 0; i < ShieldBars.Num(); ++i)
			{
				if (!ShieldBars[i])
				{
					continue;
				}
				ShieldBars[i]->SetVisibility(ESlateVisibility::HitTestInvisible);
				const float Start = i * SkyburnProtocolConstants::ShieldPerBar;
				const float Fill = (i < Bars)
					? FMath::Clamp((Attr->GetShield() - Start) / SkyburnProtocolConstants::ShieldPerBar, 0.f, 1.f)
					: 0.f;
				ShieldBars[i]->SetPercent(Fill);
			}
		}
	}

	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Pawn))
	{
		if (UInventoryComponent* Inv = Character->GetInventory())
		{
			const int32 Active = Inv->GetActiveHotbarIndex();
			for (int32 i = 0; i < HotbarSlots.Num(); ++i)
			{
				const FSkyburnProtocolItemStack HotbarItem = Inv->GetHotbarSlot(i);
				const FString Name = HotbarItem.IsValid() ? HotbarItem.ItemId.ToString() : TEXT("-");
				const FString Prefix = (i == Active) ? TEXT("> ") : TEXT("  ");
				HotbarSlots[i]->SetText(FText::FromString(FString::Printf(TEXT("%s%d  %s"), *Prefix, i + 1, *Name)));
			}
		}

		if (PromptLabel)
		{
			FString Prompt = Character->GetInteractPrompt().ToString();
			Prompt.TrimStartAndEndInline();
			if (Prompt.StartsWith(TEXT("E ")) || Prompt.StartsWith(TEXT("E\t")))
			{
				Prompt.RightChopInline(1);
				Prompt.TrimStartAndEndInline();
			}
			PromptLabel->SetText(Prompt.IsEmpty() ? FText::GetEmpty() : FText::FromString(FString::Printf(TEXT("E  %s"), *Prompt)));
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
}
