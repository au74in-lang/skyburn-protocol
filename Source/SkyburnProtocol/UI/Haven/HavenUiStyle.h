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
	inline const FLinearColor PanelBg() { return FLinearColor(0.035f, 0.035f, 0.042f, 0.94f); }
	inline const FLinearColor White() { return FLinearColor(0.96f, 0.96f, 0.94f, 1.f); }
	inline const FLinearColor Yellow() { return FLinearColor(0.95f, 0.82f, 0.35f, 1.f); }
	inline const FLinearColor Muted() { return FLinearColor(0.72f, 0.73f, 0.76f, 1.f); }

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
		if (!Panel)
		{
			return;
		}
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(PanelBg());
		Brush.OutlineSettings.CornerRadii = FVector4(10.f, 10.f, 10.f, 10.f);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.Width = 1.2f;
		Brush.OutlineSettings.Color = FLinearColor(0.92f, 0.93f, 0.95f, 0.28f);
		Panel->SetBrush(Brush);
		Panel->SetPadding(FMargin(18.f));
	}

	inline UButton* MakeButton(UWidgetTree* Tree, const FName& Name, const FString& Label, bool bSelected = false)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = MakeLabel(Tree, *FString::Printf(TEXT("%sText"), *Name.ToString()), Label, 14, bSelected ? Yellow() : White());
		Button->AddChild(Text);
		FButtonStyle Style = Button->GetStyle();
		Style.Normal.TintColor = FSlateColor(FLinearColor(0.08f, 0.08f, 0.1f, 0.95f));
		Style.Hovered.TintColor = FSlateColor(FLinearColor(0.14f, 0.13f, 0.1f, 0.98f));
		Style.Pressed.TintColor = FSlateColor(FLinearColor(0.18f, 0.16f, 0.1f, 1.f));
		Button->SetStyle(Style);
		return Button;
	}

	inline void Place(UCanvasPanel* Root, UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (!Root || !Widget)
		{
			return;
		}
		if (UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Widget))
		{
			Slot->SetAnchors(FAnchors(0.5f, 0.5f));
			Slot->SetAlignment(FVector2D(0.5f, 0.5f));
			Slot->SetPosition(Pos);
			Slot->SetSize(Size);
		}
	}
}
