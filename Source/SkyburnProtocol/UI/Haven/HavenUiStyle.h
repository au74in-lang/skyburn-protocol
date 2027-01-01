// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

namespace HavenUi
{
	inline const FLinearColor PanelBg()     { return FLinearColor(0.032f, 0.038f, 0.055f, 0.93f); }
	inline const FLinearColor SubPanelBg()  { return FLinearColor(0.055f, 0.065f, 0.090f, 0.92f); }
	inline const FLinearColor GoldBorder()  { return FLinearColor(0.91f, 0.72f, 0.29f, 0.78f); }
	inline const FLinearColor White()       { return FLinearColor(0.96f, 0.96f, 0.94f, 1.f); }
	inline const FLinearColor Yellow()      { return FLinearColor(0.96f, 0.80f, 0.32f, 1.f); }
	inline const FLinearColor Muted()       { return FLinearColor(0.72f, 0.76f, 0.82f, 1.f); }
	inline const FLinearColor FeltGreen()   { return FLinearColor(0.04f, 0.26f, 0.16f, 0.96f); }
	inline const FLinearColor SpotRed()     { return FLinearColor(0.68f, 0.11f, 0.14f, 0.96f); }
	inline const FLinearColor SpotBlack()   { return FLinearColor(0.09f, 0.10f, 0.13f, 0.96f); }
	inline const FLinearColor SpotGreen()   { return FLinearColor(0.08f, 0.48f, 0.24f, 0.98f); }

	inline FLinearColor ChipColorForDenom(int32 Denom)
	{
		switch (Denom)
		{
		case 1000:   return FLinearColor(0.11f, 0.60f, 0.34f, 1.f); // 1K Green
		case 5000:   return FLinearColor(0.14f, 0.44f, 0.82f, 1.f); // 5K Blue
		case 10000:  return FLinearColor(0.80f, 0.18f, 0.20f, 1.f); // 10K Red
		case 25000:  return FLinearColor(0.82f, 0.25f, 0.58f, 1.f); // 25K Pink
		case 50000:  return FLinearColor(0.88f, 0.68f, 0.20f, 1.f); // 50K Gold
		case 100000: return FLinearColor(0.16f, 0.18f, 0.22f, 1.f); // 100K Carbon
		default:     return FLinearColor(0.14f, 0.16f, 0.22f, 1.f);
		}
	}

	inline UTextBlock* MakeLabel(UWidgetTree* Tree, const FName& Name, const FString& Text, int32 Size, const FLinearColor& Color = White())
	{
		UTextBlock* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Label->SetText(FText::FromString(Text));
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = Size;
		Label->SetFont(Font);
		Label->SetColorAndOpacity(FSlateColor(Color));
		Label->SetAutoWrapText(true);
		return Label;
	}

	inline void StylePanel(UBorder* Panel)
	{
		if (!Panel) return;
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(PanelBg());
		Brush.OutlineSettings.CornerRadii = FVector4(12.f, 12.f, 12.f, 12.f);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.Width = 1.6f;
		Brush.OutlineSettings.Color = GoldBorder();
		Panel->SetBrush(Brush);
		Panel->SetPadding(FMargin(18.f));
	}

	inline UButton* MakeColoredButton(UWidgetTree* Tree, const FName& Name, const FString& Label, const FLinearColor& Fill, const FLinearColor& BorderCol, int32 FontSize = 13, const FLinearColor& TextCol = White())
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = MakeLabel(Tree, *FString::Printf(TEXT("%sText"), *Name.ToString()), Label, FontSize, TextCol);
		Text->SetJustification(ETextJustify::Center);
		Button->AddChild(Text);

		auto MakeBox = [](const FLinearColor& Bg, const FLinearColor& Outline, float W)
		{
			FSlateBrush B;
			B.DrawAs = ESlateBrushDrawType::RoundedBox;
			B.TintColor = FSlateColor(Bg);
			B.OutlineSettings.CornerRadii = FVector4(5.f, 5.f, 5.f, 5.f);
			B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			B.OutlineSettings.Width = W;
			B.OutlineSettings.Color = Outline;
			return B;
		};

		FButtonStyle Style = Button->GetStyle();
		const FLinearColor HoverFill(FMath::Min(Fill.R + 0.16f, 1.f), FMath::Min(Fill.G + 0.14f, 1.f), FMath::Min(Fill.B + 0.08f, 1.f), 1.f);
		const FLinearColor PressFill(FMath::Min(Fill.R + 0.24f, 1.f), FMath::Min(Fill.G + 0.20f, 1.f), FMath::Min(Fill.B + 0.10f, 1.f), 1.f);
		Style.Normal  = MakeBox(Fill, BorderCol, 1.2f);
		Style.Hovered = MakeBox(HoverFill, Yellow(), 2.2f);
		Style.Pressed = MakeBox(PressFill, White(), 2.2f);
		Style.NormalPadding  = FMargin(6.f, 4.f);
		Style.PressedPadding = FMargin(6.f, 5.f, 6.f, 3.f);
		Button->SetStyle(Style);
		return Button;
	}

	inline UButton* MakeButton(UWidgetTree* Tree, const FName& Name, const FString& Label, bool bSelected = false)
	{
		const FLinearColor Fill = bSelected
			? FLinearColor(0.22f, 0.18f, 0.07f, 0.98f)
			: FLinearColor(0.08f, 0.095f, 0.13f, 0.95f);
		const FLinearColor Border = bSelected ? Yellow() : FLinearColor(0.91f, 0.72f, 0.29f, 0.38f);
		return MakeColoredButton(Tree, Name, Label, Fill, Border, 14, bSelected ? Yellow() : White());
	}

	inline void Place(UCanvasPanel* Root, UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (!Root || !Widget) return;
		if (UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Widget))
		{
			Slot->SetAnchors(FAnchors(0.5f, 0.5f));
			Slot->SetAlignment(FVector2D(0.5f, 0.5f));
			Slot->SetPosition(Pos);
			Slot->SetSize(Size);
		}
	}
}
