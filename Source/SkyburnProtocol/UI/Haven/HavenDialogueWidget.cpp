// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenDialogueWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenStationActor.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UHavenDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Neon Wake"), FVector2D(560.f, 420.f));
}

void UHavenDialogueWidget::SetupDealer(AHavenStationActor* Station, ESkyburnProtocolCasinoGame InGame, const FString& DealerName)
{
	StationActor = Station;
	Game = InGame;
	Speaker = DealerName;
	bQuestGiver = false;
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(DealerName));
	}
	ShowNode(0);
}

void UHavenDialogueWidget::SetupQuestGiver(AHavenStationActor* Station)
{
	StationActor = Station;
	bQuestGiver = true;
	Speaker = TEXT("Sera Holt");
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(Speaker));
	}
	ShowNode(0);
}

void UHavenDialogueWidget::ShowNode(int32 Node)
{
	CurrentNode = Node;
	FString Line;
	TArray<FString> Choices;
	if (bQuestGiver)
	{
		switch (Node)
		{
		case 1:
			Line = TEXT("The Relay on the plaza ring takes Accept, Track, and Abandon. I only point.");
			Choices = { TEXT("Back"), TEXT("Leave") };
			break;
		default:
			Line = TEXT("Need work? The Haven Relay terminal is the board. I do not hand out slips.");
			Choices = { TEXT("Where is the terminal?"), TEXT("Leave") };
			break;
		}
	}
	else
	{
		const FString GameName = Game == ESkyburnProtocolCasinoGame::Blackjack ? TEXT("blackjack")
			: Game == ESkyburnProtocolCasinoGame::Dice ? TEXT("drift dice") : TEXT("slots");
		switch (Node)
		{
		case 1:
			if (Game == ESkyburnProtocolCasinoGame::Blackjack)
			{
				Line = TEXT("Dealer stands on 17. Natural 21 pays 3 to 2. Push returns the hand. Chips only.");
			}
			else if (Game == ESkyburnProtocolCasinoGame::Dice)
			{
				Line = TEXT("Two dice. Low is 6 or less, high is 8 or more, both pay even. Seven pays 4 to 1.");
			}
			else
			{
				Line = TEXT("Three reels. Three of a kind pays 8 to 1, relic three pays 16 to 1, a pair pays 1 to 2.");
			}
			Choices = { TEXT("Back"), TEXT("Leave") };
			break;
		case 2:
			Line = TEXT("House keeps the lights on. You keep the stories. Pick a chip when you sit.");
			Choices = { TEXT("Back"), TEXT("Leave") };
			break;
		default:
			Line = FString::Printf(TEXT("Welcome to Neon Wake. %s table is open. Scrip only, chips on the felt."), *GameName);
			Choices = { FString::Printf(TEXT("Play %s"), *GameName), TEXT("Rules"), TEXT("Banter"), TEXT("Leave") };
			break;
		}
	}

	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(Line));
	}
	RebuildChoices(Choices);
}

void UHavenDialogueWidget::RebuildChoices(const TArray<FString>& Choices)
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	ChoiceProxies.Reset();
	for (int32 i = 0; i < Choices.Num(); ++i)
	{
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Dlg%d"), i), Choices[i], i == 0);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = i;
		Proxy->OnClick.BindUObject(this, &UHavenDialogueWidget::HandleChoice);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ChoiceProxies.Add(Proxy);
		if (UVerticalBoxSlot* Slot = ContentBox->AddChildToVerticalBox(Button))
		{
			Slot->SetPadding(FMargin(0.f, 4.f));
		}
	}
}

void UHavenDialogueWidget::HandleChoice(int32 Index)
{
	APlayerController* PC = OwnerPC.Get();
	UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC);
	if (bQuestGiver)
	{
		if (CurrentNode == 0 && Index == 0)
		{
			ShowNode(1);
			return;
		}
		if (Haven) Haven->CloseOpenUi();
		return;
	}

	if (CurrentNode == 0)
	{
		if (Index == 0 && Haven)
		{
			Haven->OpenCasinoGame(Game);
			return;
		}
		if (Index == 1) { ShowNode(1); return; }
		if (Index == 2) { ShowNode(2); return; }
		if (Haven) Haven->CloseOpenUi();
		return;
	}
	if (Index == 0)
	{
		ShowNode(0);
		return;
	}
	if (Haven) Haven->CloseOpenUi();
}
