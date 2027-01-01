// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenQuestTerminalWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenQuestCatalog.h"
#include "Haven/HavenQuestStateComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"

void UHavenQuestTerminalWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("HAVEN RELAY"), FVector2D(680.f, 540.f));
	if (RootCanvas && WidgetTree)
	{
		UButton* Accept = HavenUi::MakeButton(WidgetTree, TEXT("AcceptBtn"), TEXT("Accept"), true);
		Accept->OnClicked.AddDynamic(this, &UHavenQuestTerminalWidget::AcceptClicked);
		UButton* Track = HavenUi::MakeButton(WidgetTree, TEXT("TrackBtn"), TEXT("Track"));
		Track->OnClicked.AddDynamic(this, &UHavenQuestTerminalWidget::TrackClicked);
		UButton* Abandon = HavenUi::MakeButton(WidgetTree, TEXT("AbandonBtn"), TEXT("Abandon"));
		Abandon->OnClicked.AddDynamic(this, &UHavenQuestTerminalWidget::AbandonClicked);
		HavenUi::Place(RootCanvas, Accept, FVector2D(-160.f, 220.f), FVector2D(120.f, 32.f));
		HavenUi::Place(RootCanvas, Track, FVector2D(0.f, 220.f), FVector2D(120.f, 32.f));
		HavenUi::Place(RootCanvas, Abandon, FVector2D(160.f, 220.f), FVector2D(120.f, 32.f));
	}
	SetRelayLine(TEXT("RELAY ONLINE. QUEST INDEX READY. SELECT A SLIP."));
}

void UHavenQuestTerminalWidget::SetRelayLine(const FString& Line)
{
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(Line));
	}
}

void UHavenQuestTerminalWidget::RefreshFromPlayer()
{
	VisibleIds.Reset();
	for (const FHavenQuestDef& Def : FHavenQuestCatalog::GetQuests())
	{
		VisibleIds.Add(Def.QuestId);
	}
	if (SelectedIndex >= VisibleIds.Num())
	{
		SelectedIndex = 0;
	}
	Rebuild();
}

void UHavenQuestTerminalWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	QuestProxies.Reset();

	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenQuestStateComponent* State = UHavenQuestStateComponent::FindOrAdd(PS);

	for (int32 i = 0; i < VisibleIds.Num(); ++i)
	{
		const FHavenQuestDef* Def = FHavenQuestCatalog::Find(VisibleIds[i]);
		if (!Def)
		{
			continue;
		}
		const FHavenQuestRuntime* Runtime = State ? State->FindRuntime(Def->QuestId) : nullptr;
		FString Tag = TEXT("OPEN");
		if (Runtime && Runtime->bAccepted && !Runtime->bAbandoned)
		{
			Tag = Runtime->bTracked ? TEXT("TRACK") : TEXT("HELD");
		}
		const TCHAR* Kind = Def->Kind == EHavenQuestKind::Daily ? TEXT("DAILY")
			: Def->Kind == EHavenQuestKind::Weekly ? TEXT("WEEKLY") : TEXT("STORY");
		const FString Label = FString::Printf(TEXT("[%s] %s  %s  %d scrip"), Kind, *Tag, *Def->Title, Def->RewardScrip);
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Q%d"), i), Label, i == SelectedIndex);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = i;
		Proxy->OnClick.BindUObject(this, &UHavenQuestTerminalWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		QuestProxies.Add(Proxy);
		if (UVerticalBoxSlot* BoxSlot = ContentBox->AddChildToVerticalBox(Button))
		{
			BoxSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
}

void UHavenQuestTerminalWidget::HandleAction(int32 Index)
{
	SelectedIndex = Index;
	Rebuild();
	if (VisibleIds.IsValidIndex(Index))
	{
		if (const FHavenQuestDef* Def = FHavenQuestCatalog::Find(VisibleIds[Index]))
		{
			SetRelayLine(FString::Printf(TEXT("%s // %s\n%s"), *Def->Giver, *Def->Title, *Def->Summary));
		}
	}
}

void UHavenQuestTerminalWidget::AcceptClicked()
{
	if (!VisibleIds.IsValidIndex(SelectedIndex))
	{
		return;
	}
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->RequestQuestAction(TEXT("accept"), VisibleIds[SelectedIndex]);
	}
}

void UHavenQuestTerminalWidget::TrackClicked()
{
	if (!VisibleIds.IsValidIndex(SelectedIndex))
	{
		return;
	}
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->RequestQuestAction(TEXT("track"), VisibleIds[SelectedIndex]);
	}
}

void UHavenQuestTerminalWidget::AbandonClicked()
{
	if (!VisibleIds.IsValidIndex(SelectedIndex))
	{
		return;
	}
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->RequestQuestAction(TEXT("abandon"), VisibleIds[SelectedIndex]);
	}
}
