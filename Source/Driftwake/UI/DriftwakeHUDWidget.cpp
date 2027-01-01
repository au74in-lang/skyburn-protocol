// Copyright Driftwake. All Rights Reserved.

#include "UI/DriftwakeHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "AbilitySystemComponent.h"
#include "Characters/DriftwakeCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakeGameState.h"
#include "Core/DriftwakeTypes.h"
#include "GameFramework/Pawn.h"

void UDriftwakeHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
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
	ShieldBar = MakeBar(TEXT("ShieldBar"), FLinearColor(0.35f, 0.65f, 0.95f));
	Minimap = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Minimap"));
	Minimap->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.07f, 0.7f));
	HotbarLabel = MakeLabel(TEXT("Hotbar"), TEXT("[1] [2] [3] [4] [5] [6]"), 16);
	BannerLabel = MakeLabel(TEXT("Banner"), TEXT(""), 22);
	HitmarkerLabel = MakeLabel(TEXT("Hitmarker"), TEXT(""), 28);
	PromptLabel = MakeLabel(TEXT("Prompt"), TEXT(""), 16);
	DebugLabel = MakeLabel(TEXT("Debug"), TEXT(""), 14);
	DebugLabel->SetVisibility(ESlateVisibility::Collapsed);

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
	Place(ShieldBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(28.f, -32.f), FVector2D(260.f, 12.f));
	Place(Minimap, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 24.f), FVector2D(180.f, 180.f));
	Place(HotbarLabel, FAnchors(1.f, 0.5f), FVector2D(1.f, 0.5f), FVector2D(-24.f, 0.f), FVector2D(220.f, 160.f));
	Place(BannerLabel, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 28.f), FVector2D(520.f, 36.f));
	Place(HitmarkerLabel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 0.f), FVector2D(40.f, 40.f));
	Place(PromptLabel, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -80.f), FVector2D(360.f, 28.f));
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
			if (ShieldBar)
			{
				const float MaxShield = Attr->GetMaxShield();
				ShieldBar->SetPercent(MaxShield > 0.f ? Attr->GetShield() / MaxShield : 0.f);
				ShieldBar->SetVisibility(MaxShield > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			}
		}
	}

	if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Pawn))
	{
		if (UInventoryComponent* Inv = Character->GetInventory())
		{
			FString Hotbar;
			for (int32 i = 0; i < DriftwakeConstants::HotbarSize; ++i)
			{
				const FDriftwakeItemStack Slot = Inv->GetHotbarSlot(i);
				Hotbar += FString::Printf(TEXT("[%d] %s\n"), i + 1, Slot.IsValid() ? *Slot.ItemId.ToString() : TEXT("-"));
			}
			if (HotbarLabel)
			{
				HotbarLabel->SetText(FText::FromString(Hotbar));
			}
		}
	}

	if (PromptLabel)
	{
		PromptLabel->SetText(FText::FromString(TEXT("E Interact")));
	}
}

void UDriftwakeHUDWidget::FlashHitmarker(bool bKill)
{
	HitmarkerTime = 0.18f;
	if (HitmarkerLabel)
	{
		HitmarkerLabel->SetText(FText::FromString(TEXT("+")));
		HitmarkerLabel->SetColorAndOpacity(FSlateColor(bKill ? FLinearColor(0.9f, 0.15f, 0.12f) : FLinearColor::White));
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

	if (const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr)
	{
		// Banner text is pushed through SetBanner when events fire; keep HUD ticking.
		(void)GS;
	}
}
