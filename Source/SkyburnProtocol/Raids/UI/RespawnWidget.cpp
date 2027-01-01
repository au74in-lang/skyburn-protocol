// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/RespawnWidget.h"
#include "Raids/HomeRaidSubsystem.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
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

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RespawnLabel"));
	HavenButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HavenRespawn"));
	HomeButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HomeRespawn"));

	UTextBlock* HavenText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HavenRespawnText"));
	HavenText->SetText(FText::FromString(TEXT("Haven")));
	HavenButton->AddChild(HavenText);

	UTextBlock* HomeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HomeRespawnText"));
	HomeText->SetText(FText::FromString(TEXT("Home")));
	HomeButton->AddChild(HomeText);

	HavenButton->OnClicked.AddDynamic(this, &URespawnWidget::OnHaven);
	HomeButton->OnClicked.AddDynamic(this, &URespawnWidget::OnHome);

	auto Place = [this, Root](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = Root->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	Place(Label, FVector2D(0.f, -40.f), FVector2D(420.f, 56.f));
	Place(HavenButton, FVector2D(-90.f, 30.f), FVector2D(140.f, 40.f));
	Place(HomeButton, FVector2D(90.f, 30.f), FVector2D(140.f, 40.f));
}

void URespawnWidget::Setup(float SecondsRemaining, bool bCanChooseHome)
{
	const bool bReady = SecondsRemaining <= 0.f;
	FString Line = bReady
		? FString(TEXT("Choose respawn"))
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
	if (HavenButton)
	{
		HavenButton->SetIsEnabled(bReady);
	}
	if (HomeButton)
	{
		HomeButton->SetVisibility(bCanChooseHome ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		HomeButton->SetIsEnabled(bReady);
	}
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
