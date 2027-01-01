// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenPanelWidget.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenPlayerComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/Button.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"

void UHavenPanelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	bIsFocusable = true;
}

void UHavenPanelWidget::BuildChrome(const FString& Title, const FVector2D& Size)
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}
	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HavenRoot"));
	WidgetTree->RootWidget = RootCanvas;
	Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HavenPanel"));
	HavenUi::StylePanel(Panel);
	TitleLabel = HavenUi::MakeLabel(WidgetTree, TEXT("HavenTitle"), Title, 20, HavenUi::White());
	BodyLabel = HavenUi::MakeLabel(WidgetTree, TEXT("HavenBody"), TEXT(""), 14, HavenUi::Muted());
	ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HavenContent"));
	UButton* CloseBtn = HavenUi::MakeButton(WidgetTree, TEXT("HavenClose"), TEXT("Close"));
	CloseBtn->OnClicked.AddDynamic(this, &UHavenPanelWidget::CloseClicked);

	HavenUi::Place(RootCanvas, Panel, FVector2D::ZeroVector, Size);
	HavenUi::Place(RootCanvas, TitleLabel, FVector2D(0.f, -Size.Y * 0.5f + 28.f), FVector2D(Size.X - 48.f, 28.f));
	HavenUi::Place(RootCanvas, BodyLabel, FVector2D(0.f, -Size.Y * 0.5f + 64.f), FVector2D(Size.X - 48.f, 72.f));
	HavenUi::Place(RootCanvas, ContentBox, FVector2D(0.f, 24.f), FVector2D(Size.X - 56.f, Size.Y - 160.f));
	HavenUi::Place(RootCanvas, CloseBtn, FVector2D(0.f, Size.Y * 0.5f - 32.f), FVector2D(140.f, 32.f));
}

FReply UHavenPanelWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		CloseClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UHavenPanelWidget::CloseClicked()
{
	if (APlayerController* PC = OwnerPC.Get())
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->CloseOpenUi();
			return;
		}
	}
	OnClosed.ExecuteIfBound();
	RemoveFromParent();
}
