// Copyright Driftwake. All Rights Reserved.

#include "UI/DriftwakeHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeWeaponComponent.h"
#include "AbilitySystemComponent.h"
#include "Characters/DriftwakeCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakeGameState.h"
#include "Core/DriftwakeTypes.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UDriftwakeHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UDriftwakeHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindBanner();
}

void UDriftwakeHUDWidget::BindBanner()
{
	if (bBannerBound)
	{
		return;
	}
	if (ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr)
	{
		GS->OnEventBanner.AddDynamic(this, &UDriftwakeHUDWidget::HandleBanner);
		bBannerBound = true;
	}
}

void UDriftwakeHUDWidget::HandleBanner(const FText& Message)
{
	SetBanner(Message);
}

void UDriftwakeHUDWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	HealthBar = MakeBar(TEXT("HealthBar"), FLinearColor(0.85f, 0.85f, 0.82f));
	Minimap = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Minimap"));
	Minimap->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.07f, 0.72f));
	MinimapPlayer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MinimapPlayer"));
	MinimapPlayer->SetBrushColor(FLinearColor(0.95f, 0.82f, 0.35f, 1.f));
	MinimapLabel = MakeLabel(TEXT("MinimapLabel"), TEXT(""), 12);
	CompassLabel = MakeLabel(TEXT("Compass"), TEXT("N"), 16);
	BannerLabel = MakeLabel(TEXT("Banner"), TEXT(""), 22);
	HitmarkerLabel = MakeLabel(TEXT("Hitmarker"), TEXT(""), 28);
	PromptLabel = MakeLabel(TEXT("Prompt"), TEXT(""), 16);
	AmmoLabel = MakeLabel(TEXT("Ammo"), TEXT(""), 14);
	DebugLabel = MakeLabel(TEXT("Debug"), TEXT(""), 14);
	DebugLabel->SetVisibility(ESlateVisibility::Collapsed);

	HotbarBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HotbarBox"));
	HotbarSlots.Reset();
	for (int32 i = 0; i < DriftwakeConstants::HotbarSize; ++i)
	{
		UTextBlock* SlotLabel = MakeLabel(*FString::Printf(TEXT("Hotbar%d"), i + 1), FString::Printf(TEXT("%d  -"), i + 1), 15);
		HotbarSlots.Add(SlotLabel);
		HotbarBox->AddChildToVerticalBox(SlotLabel);
	}

	auto Place = [this](UWidget* Widget, const FAnchors& Anchors, const FVector2D& Align, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(Widget))
		{
			Slot->SetAnchors(Anchors);
			Slot->SetAlignment(Align);
			Slot->SetPosition(Pos);
			Slot->SetSize(Size);
		}
	};

	Place(HealthBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f, -56.f), FVector2D(260.f, 16.f));

	ShieldBars.Reset();
	for (int32 i = 0; i < DriftwakeConstants::MaxShieldBars; ++i)
	{
		UProgressBar* Bar = MakeBar(*FString::Printf(TEXT("ShieldBar%d"), i), FLinearColor(0.35f, 0.65f, 0.95f));
		ShieldBars.Add(Bar);
		Place(Bar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f + i * 66.f, -32.f), FVector2D(60.f, 12.f));
	}

	Place(Minimap, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 24.f), FVector2D(180.f, 180.f));
	Place(MinimapPlayer, FAnchors(0.f, 0.f), FVector2D(0.5f, 0.5f), FVector2D(114.f, 114.f), FVector2D(10.f, 10.f));
	Place(MinimapLabel, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(28.f, 206.f), FVector2D(180.f, 20.f));
	Place(CompassLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 18.f), FVector2D(240.f, 24.f));
	Place(BannerLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 46.f), FVector2D(520.f, 36.f));
	Place(HotbarBox, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-24.f, -28.f), FVector2D(200.f, 170.f));
	Place(HitmarkerLabel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(40.f, 40.f));
	Place(PromptLabel, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -80.f), FVector2D(360.f, 28.f));
	Place(AmmoLabel, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-24.f, -210.f), FVector2D(160.f, 22.f));
	Place(DebugLabel, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-24.f, 24.f), FVector2D(280.f, 120.f));
}

UProgressBar* UDriftwakeHUDWidget::MakeBar(const FName& Name, const FLinearColor& Fill)
{
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
	Bar->SetPercent(1.f);
	Bar->SetFillColorAndOpacity(Fill);
	return Bar;
}

UTextBlock* UDriftwakeHUDWidget::MakeLabel(const FName& Name, const FString& Text, int32 Size)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Label->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = Size;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	return Label;
}

void UDriftwakeHUDWidget::RefreshFromPawn(APawn* Pawn)
{
	if (!Pawn)
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = UDriftwakeCombatLibrary::GetASC(Pawn))
	{
		if (const UDriftwakeAttributeSet* Attr = ASC->GetSet<UDriftwakeAttributeSet>())
		{
			if (HealthBar)
			{
				HealthBar->SetPercent(Attr->GetHealth() / DriftwakeConstants::MaxHealth);
			}

			const int32 Bars = FMath::Clamp(FMath::RoundToInt(Attr->GetShieldTier()), 0, DriftwakeConstants::MaxShieldBars);
			for (int32 i = 0; i < ShieldBars.Num(); ++i)
			{
				if (!ShieldBars[i])
				{
					continue;
				}
				if (i >= Bars)
				{
					ShieldBars[i]->SetVisibility(ESlateVisibility::Collapsed);
					continue;
				}
				ShieldBars[i]->SetVisibility(ESlateVisibility::HitTestInvisible);
				const float Start = i * DriftwakeConstants::ShieldPerBar;
				const float Fill = FMath::Clamp((Attr->GetShield() - Start) / DriftwakeConstants::ShieldPerBar, 0.f, 1.f);
				ShieldBars[i]->SetPercent(Fill);
			}
		}
	}

	if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Pawn))
	{
		if (UInventoryComponent* Inv = Character->GetInventory())
		{
			const int32 Active = Inv->GetActiveHotbarIndex();
			for (int32 i = 0; i < HotbarSlots.Num(); ++i)
			{
				const FDriftwakeItemStack Slot = Inv->GetHotbarSlot(i);
				const FString Name = Slot.IsValid() ? Slot.ItemId.ToString() : TEXT("-");
				const FString Prefix = (i == Active) ? TEXT("> ") : TEXT("  ");
				HotbarSlots[i]->SetText(FText::FromString(FString::Printf(TEXT("%s%d  %s"), *Prefix, i + 1, *Name)));
			}
		}

		if (PromptLabel)
		{
			const FText Prompt = Character->GetInteractPrompt();
			PromptLabel->SetText(Prompt.IsEmpty() ? FText::GetEmpty() : FText::FromString(FString::Printf(TEXT("E  %s"), *Prompt.ToString())));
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

		if (CompassLabel)
		{
			const float Yaw = FMath::Fmod(Pawn->GetControlRotation().Yaw + 360.f, 360.f);
			const TCHAR* Dir = TEXT("N");
			if (Yaw >= 45.f && Yaw < 135.f) Dir = TEXT("E");
			else if (Yaw >= 135.f && Yaw < 225.f) Dir = TEXT("S");
			else if (Yaw >= 225.f && Yaw < 315.f) Dir = TEXT("W");
			CompassLabel->SetText(FText::FromString(Dir));
		}
	}

	if (MinimapLabel)
	{
		if (const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr)
		{
			if (GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake)
			{
				const int32 Seconds = FMath::CeilToInt(GS->GetRaidTimeRemaining());
				MinimapLabel->SetText(FText::FromString(FString::Printf(TEXT("Ashwake  %d:%02d"), Seconds / 60, Seconds % 60)));
			}
			else if (GS->GetCurrentPlanet() == EDriftwakePlanet::Homestead)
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

void UDriftwakeHUDWidget::FlashHitmarker(bool bKill, bool bHeadshot)
{
	HitmarkerTime = 0.18f;
	if (HitmarkerLabel)
	{
		HitmarkerLabel->SetText(FText::FromString(TEXT("+")));
		const bool bRed = bKill || bHeadshot;
		HitmarkerLabel->SetColorAndOpacity(FSlateColor(bRed ? FLinearColor(0.9f, 0.15f, 0.12f) : FLinearColor::White));
	}
}

void UDriftwakeHUDWidget::SetBanner(const FText& Message)
{
	BannerTime = 3.f;
	if (BannerLabel)
	{
		BannerLabel->SetText(Message);
	}
}

void UDriftwakeHUDWidget::ToggleDebugOverlay()
{
	SetDebugOverlayVisible(!bDebugOverlayVisible);
}

void UDriftwakeHUDWidget::SetDebugOverlayVisible(bool bVisible)
{
	bDebugOverlayVisible = bVisible;
	if (DebugLabel)
	{
		DebugLabel->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UDriftwakeHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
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
