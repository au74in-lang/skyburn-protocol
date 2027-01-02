// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/RespawnWidget.h"
#include "Raids/HomeRaidSubsystem.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Styling/SlateBrush.h"
#include "Core/SkyburnProtocolTypes.h"

void URespawnWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RespawnRoot"));
	WidgetTree->RootWidget = Root;

	Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DeathBackground"));
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.TintColor = FSlateColor(FLinearColor::White);
	Background->SetBrush(Brush);
	Background->SetBrushColor(FLinearColor(0.008f, 0.008f, 0.01f, 1.f));
	if (UCanvasPanelSlot* BackSlot = Root->AddChildToCanvas(Background))
	{
		BackSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BackSlot->SetOffsets(FMargin(0.f));
	}

	auto MakeText = [this](const TCHAR* Name, int32 Size)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		Text->SetJustification(ETextJustify::Center);
		Text->SetAutoWrapText(false);
		return Text;
	};

	Label = MakeText(TEXT("RespawnLabel"), 26);
	HavenButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HavenRespawn"));
	HomeButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HomeRespawn"));

	FButtonStyle Plain;
	FSlateBrush None;
	None.DrawAs = ESlateBrushDrawType::NoDrawType;
	Plain.SetNormal(None);
	Plain.SetHovered(None);
	Plain.SetPressed(None);
	Plain.SetDisabled(None);
	Plain.SetNormalPadding(FMargin(0.f));
	Plain.SetPressedPadding(FMargin(0.f));
	HavenButton->SetStyle(Plain);
	HomeButton->SetStyle(Plain);

	UTextBlock* HavenText = MakeText(TEXT("HavenRespawnText"), 22);
	HavenText->SetText(FText::FromString(TEXT("Haven")));
	HavenButton->AddChild(HavenText);

	UTextBlock* HomeText = MakeText(TEXT("HomeRespawnText"), 22);
	HomeText->SetText(FText::FromString(TEXT("Your house")));
	HomeButton->AddChild(HomeText);

	HavenButton->OnClicked.AddDynamic(this, &URespawnWidget::OnHaven);
	HomeButton->OnClicked.AddDynamic(this, &URespawnWidget::OnHome);

	auto Place = [Root](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = Root->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	Place(Label, FVector2D(0.f, -40.f), FVector2D(700.f, 80.f));
	Place(HavenButton, FVector2D(-110.f, 40.f), FVector2D(180.f, 44.f));
	Place(HomeButton, FVector2D(110.f, 40.f), FVector2D(200.f, 44.f));
	SetOverlayOpacity(0.f);
}

void URespawnWidget::SetOverlayOpacity(float Opacity)
{
	OverlayOpacity = FMath::Clamp(Opacity, 0.f, 1.f);
	SetRenderOpacity(OverlayOpacity);
}

void URespawnWidget::Setup(float SecondsRemaining, bool bCanChooseHome)
{
	const bool bReady = SecondsRemaining <= 0.f;
	FString Line = bReady
		? FString(bCanChooseHome ? TEXT("Choose where to respawn") : TEXT("Respawning"))
		: FString::Printf(TEXT("Respawn in %.0f"), FMath::CeilToFloat(SecondsRemaining));

	if (bCanChooseHome)
	{
		if (const UHomeRaidSubsystem* Homes = GetWorld() ? GetWorld()->GetSubsystem<UHomeRaidSubsystem>() : nullptr)
		{
			if (Homes->IsHomeUnderAttack())
			{
				Line += TEXT("\nHome is under attack");
			}
		}
	}

	if (Label)
	{
		Label->SetText(FText::FromString(Line));
	}
	const ESlateVisibility ChoiceVisibility = bCanChooseHome ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	if (HavenButton)
	{
		HavenButton->SetVisibility(ChoiceVisibility);
		HavenButton->SetIsEnabled(true);
	}
	if (HomeButton)
	{
		HomeButton->SetVisibility(ChoiceVisibility);
		HomeButton->SetIsEnabled(true);
	}
}

void URespawnWidget::ShowRespawning()
{
	if (Label) Label->SetText(FText::FromString(TEXT("Respawning")));
	if (HavenButton) HavenButton->SetVisibility(ESlateVisibility::Collapsed);
	if (HomeButton) HomeButton->SetVisibility(ESlateVisibility::Collapsed);
}

void URespawnWidget::OnHaven()
{
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetOwningPlayer()))
	{
		PC->ServerChooseRespawn(ESkyburnProtocolRespawnChoice::Haven);
	}
}

void URespawnWidget::OnHome()
{
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetOwningPlayer()))
	{
		PC->ServerChooseRespawn(ESkyburnProtocolRespawnChoice::Home);
	}
}
