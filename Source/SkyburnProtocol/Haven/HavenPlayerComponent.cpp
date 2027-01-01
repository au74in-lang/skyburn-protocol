// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenCasinoActors.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenQuestCatalog.h"
#include "Haven/HavenQuestStateComponent.h"
#include "Haven/HavenRouletteTableActor.h"
#include "Haven/HavenStationActor.h"
#include "Haven/HavenWalletComponent.h"
#include "UI/Haven/HavenCasinoGameWidget.h"
#include "UI/Haven/HavenCosmeticsStoreWidget.h"
#include "UI/Haven/HavenDialogueWidget.h"
#include "UI/Haven/HavenMarketBrowseWidget.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "UI/Haven/HavenQuestTerminalWidget.h"
#include "UI/Haven/HavenQuestTrackerWidget.h"
#include "UI/Haven/HavenRouletteHudWidget.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

UHavenPlayerComponent::UHavenPlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

UHavenPlayerComponent* UHavenPlayerComponent::FindOrAdd(APlayerController* PC)
{
	if (!PC)
	{
		return nullptr;
	}
	if (UHavenPlayerComponent* Existing = PC->FindComponentByClass<UHavenPlayerComponent>())
	{
		return Existing;
	}
	UHavenPlayerComponent* Created = NewObject<UHavenPlayerComponent>(PC, TEXT("HavenPlayer"));
	Created->RegisterComponent();
	PC->AddInstanceComponent(Created);
	return Created;
}

APlayerController* UHavenPlayerComponent::GetPC() const
{
	return Cast<APlayerController>(GetOwner());
}

void UHavenPlayerComponent::EnsureWidgets()
{
	APlayerController* PC = GetPC();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (!DialogueWidget)
	{
		DialogueWidget = CreateWidget<UHavenDialogueWidget>(PC, UHavenDialogueWidget::StaticClass());
		if (DialogueWidget) DialogueWidget->SetOwnerController(PC);
	}
	if (!CasinoWidget)
	{
		CasinoWidget = CreateWidget<UHavenCasinoGameWidget>(PC, UHavenCasinoGameWidget::StaticClass());
		if (CasinoWidget) CasinoWidget->SetOwnerController(PC);
	}
	if (!RouletteHud)
	{
		RouletteHud = CreateWidget<UHavenRouletteHudWidget>(PC, UHavenRouletteHudWidget::StaticClass());
		if (RouletteHud) RouletteHud->SetOwnerController(PC);
	}
	if (!CosmeticsWidget)
	{
		CosmeticsWidget = CreateWidget<UHavenCosmeticsStoreWidget>(PC, UHavenCosmeticsStoreWidget::StaticClass());
		if (CosmeticsWidget) CosmeticsWidget->SetOwnerController(PC);
	}
	if (!QuestWidget)
	{
		QuestWidget = CreateWidget<UHavenQuestTerminalWidget>(PC, UHavenQuestTerminalWidget::StaticClass());
		if (QuestWidget) QuestWidget->SetOwnerController(PC);
	}
	if (!TrackerWidget)
	{
		TrackerWidget = CreateWidget<UHavenQuestTrackerWidget>(PC, UHavenQuestTrackerWidget::StaticClass());
		if (TrackerWidget)
		{
			TrackerWidget->AddToViewport(8);
		}
	}
	if (!MarketWidget)
	{
		MarketWidget = CreateWidget<UHavenMarketBrowseWidget>(PC, UHavenMarketBrowseWidget::StaticClass());
		if (MarketWidget) MarketWidget->SetOwnerController(PC);
	}
}

void UHavenPlayerComponent::HideAllPanels()
{
	if (DialogueWidget) DialogueWidget->RemoveFromParent();
	if (CasinoWidget) CasinoWidget->RemoveFromParent();
	if (RouletteHud) RouletteHud->RemoveFromParent();
	if (CosmeticsWidget) CosmeticsWidget->RemoveFromParent();
	if (QuestWidget) QuestWidget->RemoveFromParent();
	if (MarketWidget) MarketWidget->RemoveFromParent();
	OpenKind = EHavenPanelKind::None;
}

void UHavenPlayerComponent::ApplyCursor(bool bVisible)
{
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetPC()))
	{
		PC->SetMenuCursorVisible(bVisible || PC->IsAnyMenuOpen());
	}
	else if (APlayerController* PC = GetPC())
	{
		PC->bShowMouseCursor = bVisible;
	}
}

void UHavenPlayerComponent::ShowPanel(UHavenPanelWidget* Panel, EHavenPanelKind Kind)
{
	HideAllPanels();
	OpenKind = Kind;
	if (Panel)
	{
		Panel->AddToViewport(40);
		Panel->SetKeyboardFocus();
	}
	ApplyCursor(true);
}

bool UHavenPlayerComponent::IsBlockingUi() const
{
	return OpenKind != EHavenPanelKind::None;
}

bool UHavenPlayerComponent::TryHandleEscape()
{
	if (!IsBlockingUi())
	{
		return false;
	}
	CloseOpenUi();
	return true;
}

void UHavenPlayerComponent::CloseOpenUi()
{
	HideAllPanels();
	ActiveRoulette.Reset();
	ApplyCursor(false);
}

void UHavenPlayerComponent::OpenStation(AHavenStationActor* Station)
{
	APlayerController* PC = GetPC();
	if (!Station || !PC)
	{
		return;
	}
	if (!PC->IsLocalController())
	{
		ClientOpenStation(Station);
		return;
	}
	ClientOpenStation_Implementation(Station);
}

void UHavenPlayerComponent::ClientOpenStation_Implementation(AHavenStationActor* Station)
{
	EnsureWidgets();
	if (!Station)
	{
		return;
	}
	switch (Station->StationKind)
	{
	case EHavenStationKind::CasinoDealer:
		if (DialogueWidget)
		{
			const AHavenCasinoDealerActor* Dealer = Cast<AHavenCasinoDealerActor>(Station);
			DialogueWidget->SetupDealer(Station, Dealer ? Dealer->Game : ESkyburnProtocolCasinoGame::Slots, Station->DisplayName.ToString());
			ShowPanel(DialogueWidget, EHavenPanelKind::Dialogue);
		}
		break;
	case EHavenStationKind::CasinoTable:
		if (const AHavenCasinoTableActor* Table = Cast<AHavenCasinoTableActor>(Station))
		{
			OpenCasinoGame(Table->Game);
		}
		break;
	case EHavenStationKind::RouletteTable:
		BeginRoulettePlay(Cast<AHavenRouletteTableActor>(Station));
		break;
	case EHavenStationKind::CosmeticsKiosk:
		OpenCosmeticsStore();
		break;
	case EHavenStationKind::QuestTerminal:
		OpenQuestTerminal();
		break;
	case EHavenStationKind::QuestGiver:
		if (DialogueWidget)
		{
			DialogueWidget->SetupQuestGiver(Station);
			ShowPanel(DialogueWidget, EHavenPanelKind::Dialogue);
		}
		break;
	case EHavenStationKind::MarketStall:
		OpenMarketStall(Station->DisplayName.ToString());
		break;
	case EHavenStationKind::Seat:
		if (AHavenSeatActor* Seat = Cast<AHavenSeatActor>(Station))
		{
			const bool bSit = ActiveSeat.Get() != Seat;
			SetSeated(Seat, bSit);
		}
		break;
	default:
		break;
	}
}

void UHavenPlayerComponent::OpenCasinoGame(ESkyburnProtocolCasinoGame Game)
{
	EnsureWidgets();
	if (!CasinoWidget)
	{
		return;
	}
	CasinoWidget->SetupGame(Game);
	EHavenPanelKind Kind = EHavenPanelKind::Slots;
	if (Game == ESkyburnProtocolCasinoGame::Blackjack) Kind = EHavenPanelKind::Blackjack;
	if (Game == ESkyburnProtocolCasinoGame::Dice) Kind = EHavenPanelKind::DriftDice;
	ShowPanel(CasinoWidget, Kind);
}

void UHavenPlayerComponent::OpenCosmeticsStore()
{
	EnsureWidgets();
	if (CosmeticsWidget)
	{
		CosmeticsWidget->RefreshCatalog();
		ShowPanel(CosmeticsWidget, EHavenPanelKind::Cosmetics);
	}
}

void UHavenPlayerComponent::OpenQuestTerminal()
{
	EnsureWidgets();
	if (QuestWidget)
	{
		QuestWidget->RefreshFromPlayer();
		ShowPanel(QuestWidget, EHavenPanelKind::QuestTerminal);
	}
}

void UHavenPlayerComponent::OpenMarketStall(const FString& StallName)
{
	EnsureWidgets();
	if (MarketWidget)
	{
		MarketWidget->SetupStall(StallName);
		ShowPanel(MarketWidget, EHavenPanelKind::MarketBrowse);
	}
}

void UHavenPlayerComponent::BeginRoulettePlay(AHavenRouletteTableActor* Table)
{
	EnsureWidgets();
	ActiveRoulette = Table;
	if (RouletteHud)
	{
		RouletteHud->SetupTable(Table);
		ShowPanel(RouletteHud, EHavenPanelKind::RoulettePlay);
	}
}

void UHavenPlayerComponent::RequestCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice)
{
	ServerCasinoPlay(Game, Amount, Choice);
}

void UHavenPlayerComponent::RequestRouletteBet(FName SpotId, int32 Amount)
{
	ServerRouletteBet(ActiveRoulette.Get(), SpotId, Amount);
}

void UHavenPlayerComponent::RequestRouletteClear()
{
	ServerRouletteClear(ActiveRoulette.Get());
}

void UHavenPlayerComponent::RequestQuestAction(FName Action, FName QuestId)
{
	ServerQuestAction(Action, QuestId);
}

void UHavenPlayerComponent::SetSeated(AHavenSeatActor* Seat, bool bSit)
{
	ActiveSeat = bSit ? Seat : nullptr;
	ServerSetSeated(Seat, bSit);
}

void UHavenPlayerComponent::ClientCasinoStatus_Implementation(const FString& Status)
{
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(FText::FromString(Status));
	}
	if (RouletteHud && OpenKind == EHavenPanelKind::RoulettePlay)
	{
		RouletteHud->RefreshFromTable();
	}
}

void UHavenPlayerComponent::ClientQuestStatus_Implementation(const FString& Status)
{
	if (QuestWidget)
	{
		QuestWidget->SetRelayLine(Status);
		QuestWidget->RefreshFromPlayer();
	}
	if (TrackerWidget)
	{
		TrackerWidget->RefreshFromPlayer(GetPC());
	}
}

static int32 HavenDrawCard()
{
	return FMath::RandRange(1, 13);
}

static int32 HavenHandValue(const TArray<int32>& Cards)
{
	int32 Total = 0;
	int32 Aces = 0;
	for (const int32 Card : Cards)
	{
		if (Card == 1)
		{
			++Aces;
			Total += 11;
		}
		else
		{
			Total += FMath::Min(Card, 10);
		}
	}
	while (Total > 21 && Aces > 0)
	{
		Total -= 10;
		--Aces;
	}
	return Total;
}

void UHavenPlayerComponent::ServerCasinoPlay_Implementation(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS);
	if (!Wallet || !Pawn)
	{
		ClientCasinoStatus(TEXT("No wallet."));
		return;
	}

	FText Error;
	if (Game == ESkyburnProtocolCasinoGame::Blackjack && (Choice == TEXT("hit") || Choice == TEXT("stand")))
	{
		if (!bBlackjackLive)
		{
			ClientCasinoStatus(TEXT("Deal a hand first."));
			return;
		}
		if (Choice == TEXT("hit"))
		{
			BlackjackPlayer.Add(HavenDrawCard());
			if (HavenHandValue(BlackjackPlayer) > 21)
			{
				bBlackjackLive = false;
				ClientCasinoStatus(FString::Printf(TEXT("Bust. Hand %d."), HavenHandValue(BlackjackPlayer)));
			}
			else
			{
				ClientCasinoStatus(FString::Printf(TEXT("Hand %d. Hit or stand."), HavenHandValue(BlackjackPlayer)));
			}
			return;
		}

		while (HavenHandValue(BlackjackDealer) < 17)
		{
			BlackjackDealer.Add(HavenDrawCard());
		}
		const int32 PlayerValue = HavenHandValue(BlackjackPlayer);
		const int32 DealerValue = HavenHandValue(BlackjackDealer);
		bBlackjackLive = false;
		if (PlayerValue > 21)
		{
			ClientCasinoStatus(TEXT("Bust."));
		}
		else if (DealerValue > 21 || PlayerValue > DealerValue)
		{
			const bool bNatural = PlayerValue == 21 && BlackjackPlayer.Num() == 2;
			const int32 Credit = bNatural ? FMath::RoundToInt(BlackjackBet * 2.5f) : BlackjackBet * 2;
			Wallet->CreditWin(Credit);
			ClientCasinoStatus(FString::Printf(TEXT("You win. Paid %d. Hand %d vs %d."), Credit, PlayerValue, DealerValue));
		}
		else if (PlayerValue == DealerValue)
		{
			Wallet->CreditWin(BlackjackBet);
			ClientCasinoStatus(TEXT("Push. Bet returned."));
		}
		else
		{
			ClientCasinoStatus(FString::Printf(TEXT("Dealer wins. Hand %d vs %d."), PlayerValue, DealerValue));
		}
		return;
	}

	if (!Wallet->TryWager(Amount, Error, Game, 0))
	{
		ClientCasinoStatus(Error.ToString());
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Slots)
	{
		const int32 A = FMath::RandRange(0, 4);
		const int32 B = FMath::RandRange(0, 4);
		const int32 C = FMath::RandRange(0, 4);
		int32 Credit = 0;
		if (A == B && B == C)
		{
			Credit = Amount * (A == 3 ? 16 : 8);
		}
		else if (A == B || B == C || A == C)
		{
			Credit = FMath::RoundToInt(Amount * 1.5f);
		}
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
		}
		ClientCasinoStatus(FString::Printf(TEXT("Reels %d %d %d. Paid %d."), A, B, C, Credit));
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Dice)
	{
		const int32 Total = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
		int32 Credit = 0;
		if (Choice == TEXT("low") && Total <= 6) Credit = Amount * 2;
		else if (Choice == TEXT("high") && Total >= 8) Credit = Amount * 2;
		else if (Choice == TEXT("seven") && Total == 7) Credit = Amount * 5;
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
		}
		ClientCasinoStatus(FString::Printf(TEXT("Rolled %d. Paid %d."), Total, Credit));
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Blackjack && Choice == TEXT("deal"))
	{
		BlackjackBet = Amount;
		BlackjackPlayer = { HavenDrawCard(), HavenDrawCard() };
		BlackjackDealer = { HavenDrawCard(), HavenDrawCard() };
		bBlackjackLive = true;
		if (HavenHandValue(BlackjackPlayer) == 21)
		{
			bBlackjackLive = false;
			const int32 Credit = FMath::RoundToInt(Amount * 2.5f);
			Wallet->CreditWin(Credit);
			ClientCasinoStatus(FString::Printf(TEXT("Natural 21. Paid %d."), Credit));
			return;
		}
		ClientCasinoStatus(FString::Printf(TEXT("Hand %d. Dealer shows %d. Hit or stand."), HavenHandValue(BlackjackPlayer), BlackjackDealer[0] == 1 ? 11 : FMath::Min(BlackjackDealer[0], 10)));
	}
}

void UHavenPlayerComponent::ServerRouletteBet_Implementation(AHavenRouletteTableActor* Table, FName SpotId, int32 Amount)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	FText Error;
	if (!Table || !Table->TryPlaceChip(Pawn, SpotId, Amount, Error))
	{
		ClientCasinoStatus(Error.IsEmpty() ? TEXT("Bet refused.") : Error.ToString());
		return;
	}
	ClientCasinoStatus(Error.ToString());
}

void UHavenPlayerComponent::ServerRouletteClear_Implementation(AHavenRouletteTableActor* Table)
{
	APlayerController* PC = GetPC();
	FText Error;
	if (Table)
	{
		Table->TryClearBets(PC ? PC->GetPawn() : nullptr, Error);
	}
	ClientCasinoStatus(Error.ToString());
}

void UHavenPlayerComponent::ServerQuestAction_Implementation(FName Action, FName QuestId)
{
	APlayerController* PC = GetPC();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenQuestStateComponent* State = UHavenQuestStateComponent::FindOrAdd(PS);
	FText Message;
	if (!State)
	{
		ClientQuestStatus(TEXT("RELAY OFFLINE."));
		return;
	}
	if (Action == TEXT("accept")) State->AcceptQuest(QuestId, Message);
	else if (Action == TEXT("track")) State->TrackQuest(QuestId, Message);
	else if (Action == TEXT("abandon")) State->AbandonQuest(QuestId, Message);
	else Message = FText::FromString(TEXT("Unknown relay command."));
	ClientQuestStatus(Message.ToString());
}

void UHavenPlayerComponent::ServerSetSeated_Implementation(AHavenSeatActor* Seat, bool bSit)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (Seat && Pawn)
	{
		Seat->SetOccupiedBy(Pawn, bSit);
	}
}

void UHavenPlayerComponent::TickRouletteClick()
{
	APlayerController* PC = GetPC();
	AHavenRouletteTableActor* Table = ActiveRoulette.Get();
	if (!PC || !Table || OpenKind != EHavenPanelKind::RoulettePlay)
	{
		bRouletteMouseDown = false;
		return;
	}
	if (RouletteHud)
	{
		RouletteHud->RefreshFromTable();
	}
	const bool bDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	if (bDown && !bRouletteMouseDown)
	{
		FHitResult Hit;
		if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
		{
			const FName SpotId = Table->FindSpotFromHit(Hit.GetComponent());
			if (!SpotId.IsNone() && RouletteHud)
			{
				RequestRouletteBet(SpotId, RouletteHud->GetSelectedChip());
			}
		}
	}
	bRouletteMouseDown = bDown;
}

void UHavenPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* PC = GetPC();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	EnsureWidgets();
	if (TrackerWidget)
	{
		TrackerWidget->RefreshFromPlayer(PC);
	}
	TickRouletteClick();
}
