// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenQuestTrackerWidget.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenQuestCatalog.h"
#include "Haven/HavenQuestStateComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UHavenQuestTrackerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TrackerRoot"));
	WidgetTree->RootWidget = Root;
	Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TrackerFrame"));
	HavenUi::StylePanel(Frame);
	Label = HavenUi::MakeLabel(WidgetTree, TEXT("TrackerLabel"), TEXT(""), 13, HavenUi::White());
	Frame->SetContent(Label);
	if (UCanvasPanelSlot* BoxSlot = Root->AddChildToCanvas(Frame))
	{
		BoxSlot->SetAnchors(FAnchors(0.f, 0.f));
		BoxSlot->SetAlignment(FVector2D(0.f, 0.f));
		BoxSlot->SetPosition(FVector2D(24.f, 96.f));
		BoxSlot->SetSize(FVector2D(280.f, 72.f));
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UHavenQuestTrackerWidget::RefreshFromPlayer(APlayerController* PC)
{
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenQuestStateComponent* State = UHavenQuestStateComponent::FindOrAdd(PS);
	const FName Tracked = State ? State->GetTrackedQuestId() : NAME_None;
	if (Tracked.IsNone())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	const FHavenQuestDef* Def = FHavenQuestCatalog::Find(Tracked);
	const FHavenQuestRuntime* Runtime = State ? State->FindRuntime(Tracked) : nullptr;
	if (Label && Def)
	{
		Label->SetText(FText::FromString(FString::Printf(TEXT("%s\n%d / %d"), *Def->Title, Runtime ? Runtime->Progress : 0, Def->Goal)));
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}
