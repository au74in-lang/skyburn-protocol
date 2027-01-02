// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenPlayerComponent.h"
#include "UI/SkyburnProtocolHUDWidget.h"
#include "Ships/SkyburnProtocolShipHUDWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Haven/HavenBlackjackDev.h"
#include "Haven/HavenBlackjackTableActor.h"
#include "Haven/HavenCasinoActors.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenBlackjackRules.h"
#include "Haven/HavenQuestCatalog.h"
#include "Haven/HavenQuestStateComponent.h"
#include "Haven/HavenRouletteTableActor.h"
#include "Haven/HavenStationActor.h"
#include "Haven/HavenWalletComponent.h"
#include "UI/Haven/HavenCasinoGameWidget.h"
#include "UI/Haven/HavenSlotsWidget.h"
#include "UI/Haven/HavenCosmeticsStoreWidget.h"
#include "UI/Haven/HavenDialogueWidget.h"
#include "UI/Haven/HavenMarketBrowseWidget.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "UI/Haven/HavenQuestTerminalWidget.h"
#include "UI/Haven/HavenQuestTrackerWidget.h"
#include "UI/Haven/HavenRouletteHudWidget.h"
#include "UI/Haven/HavenExchangeWidget.h"
#include "UI/Haven/HavenResultBannerWidget.h"
#include "Haven/HavenChipBagComponent.h"
#include "Haven/HavenStationActor.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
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
	if (!SlotsWidget)
	{
		SlotsWidget = CreateWidget<UHavenSlotsWidget>(PC, UHavenSlotsWidget::StaticClass());
		if (SlotsWidget) SlotsWidget->SetOwnerController(PC);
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
	if (!ExchangeWidget)
	{
		ExchangeWidget = CreateWidget<UHavenExchangeWidget>(PC, UHavenExchangeWidget::StaticClass());
		if (ExchangeWidget) ExchangeWidget->SetOwnerController(PC);
	}
	if (!ResultBanner)
	{
		ResultBanner = CreateWidget<UHavenResultBannerWidget>(PC, UHavenResultBannerWidget::StaticClass());
		if (ResultBanner)
		{
			ResultBanner->AddToViewport(60);
		}
	}
}

void UHavenPlayerComponent::HideAllPanels()
{
	if (DialogueWidget) DialogueWidget->RemoveFromParent();
	if (CasinoWidget) CasinoWidget->RemoveFromParent();
	if (SlotsWidget) SlotsWidget->RemoveFromParent();
	if (RouletteHud) RouletteHud->RemoveFromParent();
	if (CosmeticsWidget) CosmeticsWidget->RemoveFromParent();
	if (QuestWidget) QuestWidget->RemoveFromParent();
	if (MarketWidget) MarketWidget->RemoveFromParent();
	if (ExchangeWidget) ExchangeWidget->RemoveFromParent();
	OpenKind = EHavenPanelKind::None;
}

void UHavenPlayerComponent::ApplyCursor(bool bVisible)
{
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetPC()))
	{
		PC->SetMenuCursorVisible(bVisible || PC->IsAnyMenuOpen());
	}
	else if (APlayerController* BasePC = GetPC())
	{
		BasePC->bShowMouseCursor = bVisible;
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
	if (OpenKind == EHavenPanelKind::Exchange && ActiveCasino.IsValid())
	{
		if (ExchangeWidget) ExchangeWidget->RemoveFromParent();
		OpenKind = EHavenPanelKind::CasinoPlay;
		ApplyCursor(true);
		return true;
	}
	CloseOpenUi();
	return true;
}

void UHavenPlayerComponent::CloseOpenUi()
{
	WalkAwayFromCasino();
	HideAllPanels();
	ActiveRoulette.Reset();
	ActiveCasino.Reset();
	ApplyCursor(false);
}

void UHavenPlayerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	WalkAwayFromCasino();
	Super::EndPlay(EndPlayReason);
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
	case EHavenStationKind::CasinoTable:
	case EHavenStationKind::SlotMachine:
	case EHavenStationKind::RouletteTable:
		EngageCasino(Station);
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
	(void)Game;
}

void UHavenPlayerComponent::OpenSlotsMachine()
{
}

void UHavenPlayerComponent::GrantDevBlackjackChips()
{
	if (!HavenBlackjackDev::Enabled(GetWorld())) return;
	APlayerController* PC = GetPC();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	if (!PS || !PS->HasAuthority()) return;

	if (!bDevBlackjackChipsGranted)
	{
		UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
		if (Bag)
		{
			Bag->AddChip(1000, 100);
			Bag->AddChip(5000, 20);
			Bag->AddChip(10000, 10);
			Bag->AddChip(25000, 4);
			Bag->AddChip(50000, 4);
			Bag->AddChip(100000, 4);
			bDevBlackjackChipsGranted = true;
			UE_LOG(LogTemp, Log, TEXT("Granted 1000000 development blackjack test chips"));
		}
	}
}

void UHavenPlayerComponent::EngageCasino(AHavenStationActor* Station)
{
	if (!Station)
	{
		return;
	}
	HideAllPanels();
	ActiveCasino = Station;
	ActiveRoulette = Cast<AHavenRouletteTableActor>(Station);
	if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
	{
		Blackjack->SetSelectedChipVisual(SelectedChip);
	}

	// Give play-in-editor testers enough chips to try the casino.
	GrantDevBlackjackChips();
	if (!HavenBlackjackDev::Enabled(GetWorld()) && GetWorld() && GetWorld()->WorldType == EWorldType::PIE)
	{
		APlayerController* TestPC = GetPC();
		ASkyburnProtocolPlayerState* PS = TestPC ? TestPC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
		if (PS && PS->HasAuthority())
		{
			UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
			if (Bag && Bag->GetChipValue() == 0 && PS->GetCurrency() == 0)
			{
				Bag->AddChip(1000, 20);
				Bag->AddChip(5000, 6);
			}
		}
	}
	if (AHavenBlackjackTableActor* BlackjackSeat = Cast<AHavenBlackjackTableActor>(Station))
	{
		if (APlayerController* SeatPC = GetPC())
		{
			if (APawn* SeatPawn = SeatPC->GetPawn())
			{
				BlackjackSeat->Sit(SeatPawn);
			}
		}
	}
	OpenKind = EHavenPanelKind::CasinoPlay;
	EnterCasinoSeat(Station);
	ApplyCursor(true);
}

bool UHavenPlayerComponent::IsEngagedWith(const AHavenStationActor* Station) const
{
	return Station && ActiveCasino.Get() == Station && OpenKind == EHavenPanelKind::CasinoPlay;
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
	EngageCasino(Table);
}

void UHavenPlayerComponent::RequestCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice)
{
	ServerCasinoPlay(Game, Amount, Choice);
}

void UHavenPlayerComponent::RequestBlackjackDeal(int32 MainBet, const TArray<int32>& SideStakes)
{
	ServerBlackjackDeal(MainBet, SideStakes);
}

void UHavenPlayerComponent::RequestInsurance(int32 Amount)
{
	ServerInsurance(Amount);
}

void UHavenPlayerComponent::RequestRouletteBet(FName SpotId, int32 Amount)
{
	ServerRouletteBet(ActiveRoulette.Get(), SpotId, Amount);
	if (RouletteHud) { RouletteHud->RecordSpotBet(SpotId, Amount); }
}

void UHavenPlayerComponent::RequestRouletteClear()
{
	ServerRouletteClear(ActiveRoulette.Get());
	if (RouletteHud) { RouletteHud->ClearLocalSpotBets(); }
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

void UHavenPlayerComponent::ClientSlotsResult_Implementation(int32 ReelA, int32 ReelB, int32 ReelC, int32 Paid, const FString& Message)
{
	if (SlotsWidget)
	{
		SlotsWidget->ShowResult(ReelA, ReelB, ReelC, Paid, Message);
	}
}

void UHavenPlayerComponent::ClientBlackjackView_Implementation(const FString& HandsText, int32 ActiveIndex, bool bInInsuranceOpen)
{
	if (CasinoWidget)
	{
		CasinoWidget->ShowHands(HandsText, ActiveIndex, bInInsuranceOpen);
	}
}

void UHavenPlayerComponent::ClientCasinoStatus_Implementation(const FString& Status)
{
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(FText::FromString(Status));
	}
	if (SlotsWidget && OpenKind == EHavenPanelKind::Slots)
	{
		SlotsWidget->SetMachineStatus(Status);
	}
	(void)Status;
	if (ExchangeWidget && OpenKind == EHavenPanelKind::Exchange)
	{
		ExchangeWidget->RefreshFromPlayer();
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
	if (Game == ESkyburnProtocolCasinoGame::Blackjack && (Choice == TEXT("hit") || Choice == TEXT("stand") || Choice == TEXT("double") || Choice == TEXT("split")))
	{
		if (!bBlackjackLive || !BlackjackHands.IsValidIndex(ActiveHandIndex))
		{
			ClientCasinoStatus(TEXT("Deal a hand first."));
			return;
		}
		if (bInsuranceOpen)
		{
			ClientCasinoStatus(TEXT("Take insurance or decline, then play."));
			return;
		}

		FHavenBJHand& Hand = BlackjackHands[ActiveHandIndex];
		if (Choice == TEXT("hit"))
		{
			if (!CanHitActiveHand())
			{
				ClientCasinoStatus(TEXT("This hand cannot hit."));
				return;
			}
			const FHavenCard Hit = HavenBlackjackRules::DrawCard();
			Hand.Ranks.Add(Hit.Rank);
			Hand.Suits.Add(Hit.Suit);
			SyncActiveHand();
			if (HavenHandValue(Hand.Ranks) > 21 || HavenHandValue(Hand.Ranks) == 21)
			{
				Hand.bDone = true;
				AdvanceOrFinish(Wallet, HavenHandValue(Hand.Ranks) > 21 ? TEXT("Bust.") : TEXT(""));
			}
			else
			{
				PublishBlackjackView(FString::Printf(TEXT("Hand %d. Hit, stand, double, or split."), HavenHandValue(Hand.Ranks)));
			}
			return;
		}
		if (Choice == TEXT("double"))
		{
			if (!CanDoubleActiveHand())
			{
				ClientCasinoStatus(TEXT("Double is not available."));
				return;
			}
			FText DoubleError;
			if (!Wallet->TryHandWager(Hand.Bet, DoubleError, Hand.Bet * 2))
			{
				ClientCasinoStatus(DoubleError.ToString());
				return;
			}
			Hand.Bet *= 2;
			Hand.bDoubled = true;
			const FHavenCard Hit = HavenBlackjackRules::DrawCard();
			Hand.Ranks.Add(Hit.Rank);
			Hand.Suits.Add(Hit.Suit);
			Hand.bDone = true;
			SyncActiveHand();
			AdvanceOrFinish(Wallet, TEXT("Doubled."));
			return;
		}
		if (Choice == TEXT("split"))
		{
			if (!CanSplitActiveHand())
			{
				ClientCasinoStatus(TEXT("Split is not available."));
				return;
			}
			FText SplitError;
			if (!Wallet->TryHandWager(Hand.Bet, SplitError, Hand.Bet))
			{
				ClientCasinoStatus(SplitError.ToString());
				return;
			}
			FHavenBJHand NewHand;
			NewHand.Ranks = { Hand.Ranks[1] };
			NewHand.Suits = { Hand.Suits.IsValidIndex(1) ? Hand.Suits[1] : 0 };
			NewHand.Bet = Hand.Bet;
			NewHand.bFromSplit = true;
			Hand.Ranks.SetNum(1);
			Hand.Suits.SetNum(1);
			Hand.bFromSplit = true;
			const FHavenCard A = HavenBlackjackRules::DrawCard();
			const FHavenCard B = HavenBlackjackRules::DrawCard();
			Hand.Ranks.Add(A.Rank);
			Hand.Suits.Add(A.Suit);
			NewHand.Ranks.Add(B.Rank);
			NewHand.Suits.Add(B.Suit);
			const bool bSplitAces = Hand.Ranks[0] == 1;
			if (bSplitAces && !FHavenCasinoConfig::Get().bHitSplitAces)
			{
				Hand.bDone = true;
				NewHand.bDone = true;
			}
			BlackjackHands.Insert(NewHand, ActiveHandIndex + 1);
			SyncActiveHand();
			if (Hand.bDone)
			{
				AdvanceOrFinish(Wallet, TEXT("Split aces."));
			}
			else
			{
				PublishBlackjackView(TEXT("Split. Play the highlighted hand."));
			}
			return;
		}

		Hand.bDone = true;
		AdvanceOrFinish(Wallet, TEXT(""));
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
		ClientSlotsResult(A, B, C, Credit, FString::Printf(TEXT("Payline paid %d scrip."), Credit));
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
		ServerBlackjackDeal(Amount, TArray<int32>());
	}
}

static bool HavenPlaceSideCircle(UHavenWalletComponent* Wallet, int32 Total, int32& Placed, FText& Error)
{
	int32 Remaining = Total;
	const TArray<int32>& Chips = FHavenCasinoConfig::BlackjackSideBets().Denominations;
	while (Remaining > 0)
	{
		int32 Chip = 0;
		for (int32 i = Chips.Num() - 1; i >= 0; --i)
		{
			if (Chips[i] <= Remaining)
			{
				Chip = Chips[i];
				break;
			}
		}
		if (Chip <= 0 || !Wallet->TrySideBet(Chip, Error, Placed))
		{
			return false;
		}
		Placed += Chip;
		Remaining -= Chip;
	}
	return true;
}

void UHavenPlayerComponent::SettleImmediateSideBets(UHavenWalletComponent* Wallet, FString& SideLine)
{
	if (!Wallet || BlackjackPlayer.Num() < 2 || BlackjackDealer.Num() < 1)
	{
		return;
	}
	const FHavenCard P1{ BlackjackPlayer[0], BlackjackPlayerSuits.IsValidIndex(0) ? BlackjackPlayerSuits[0] : 0 };
	const FHavenCard P2{ BlackjackPlayer[1], BlackjackPlayerSuits.IsValidIndex(1) ? BlackjackPlayerSuits[1] : 0 };
	const FHavenCard Up{ BlackjackDealer[0], BlackjackDealerSuits.IsValidIndex(0) ? BlackjackDealerSuits[0] : 0 };
	const FHavenCard Hole{ BlackjackDealer.IsValidIndex(1) ? BlackjackDealer[1] : 1, BlackjackDealerSuits.IsValidIndex(1) ? BlackjackDealerSuits[1] : 0 };
	const bool bDealerBJ = BlackjackDealer.Num() >= 2 && HavenBlackjackRules::IsBlackjack(Up, Hole);
	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);

	auto Pay = [&](int32 Index, FName Outcome, float ExtraOdds = -1.f)
	{
		if (!BlackjackSideStakes.IsValidIndex(Index) || BlackjackSideStakes[Index] <= 0 || !Bets.IsValidIndex(Index))
		{
			return;
		}
		const float Odds = ExtraOdds >= 0.f ? ExtraOdds : (Outcome.IsNone() ? 0.f : FHavenCasinoConfig::SideBetOdds(Bets[Index].Id, Outcome));
		const int32 Credit = HavenBlackjackRules::CreditFromOdds(BlackjackSideStakes[Index], Odds);
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
			SideLine += FString::Printf(TEXT(" WIN %s paid %d."), *Bets[Index].DisplayName, Credit);
		}
	};

	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		const FName Id = Bets[i].Id;
		if (Id == TEXT("perfectPairs")) Pay(i, HavenBlackjackRules::PerfectPairsOutcome(P1, P2));
		else if (Id == TEXT("twentyOnePlusThree")) Pay(i, HavenBlackjackRules::TwentyOnePlusThreeOutcome(P1, P2, Up));
		else if (Id == TEXT("luckyLadies")) Pay(i, HavenBlackjackRules::LuckyLadiesOutcome(P1, P2, bDealerBJ));
		else if (Id == TEXT("royalMatch")) Pay(i, HavenBlackjackRules::RoyalMatchOutcome(P1, P2));
		else if (Id == TEXT("matchTheDealer"))
		{
			const float OddsA = HavenBlackjackRules::MatchTheDealerOdds(P1, Up);
			const float OddsB = HavenBlackjackRules::MatchTheDealerOdds(P2, Up);
			const int32 Stake = BlackjackSideStakes.IsValidIndex(i) ? BlackjackSideStakes[i] : 0;
			int32 Credit = 0;
			if (OddsA > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(Stake, OddsA);
			if (OddsB > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(Stake, OddsB);
			if (Credit > 0)
			{
				Wallet->CreditWin(Credit);
				SideLine += FString::Printf(TEXT(" WIN Match the Dealer paid %d."), Credit);
			}
		}
		else if (Id == TEXT("luckyLucky")) Pay(i, HavenBlackjackRules::LuckyLuckyOutcome(P1, P2, Up));
		else if (Id == TEXT("hot3")) Pay(i, HavenBlackjackRules::Hot3Outcome(P1, P2, Up));
	}
}

void UHavenPlayerComponent::SyncActiveHand()
{
	if (!BlackjackHands.IsValidIndex(ActiveHandIndex))
	{
		return;
	}
	BlackjackPlayer = BlackjackHands[ActiveHandIndex].Ranks;
	BlackjackPlayerSuits = BlackjackHands[ActiveHandIndex].Suits;
	BlackjackBet = BlackjackHands[ActiveHandIndex].Bet;
}

bool UHavenPlayerComponent::CanHitActiveHand() const
{
	if (!BlackjackHands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenBJHand& Hand = BlackjackHands[ActiveHandIndex];
	if (Hand.bDone || Hand.bDoubled)
	{
		return false;
	}
	if (Hand.bFromSplit && Hand.Ranks.Num() >= 1 && Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
	{
		return false;
	}
	return HavenHandValue(Hand.Ranks) < 21;
}

bool UHavenPlayerComponent::CanDoubleActiveHand() const
{
	if (!BlackjackHands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenBJHand& Hand = BlackjackHands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2)
	{
		return false;
	}
	if (Hand.bFromSplit && !FHavenCasinoConfig::Get().bDoubleAfterSplit)
	{
		return false;
	}
	if (Hand.bFromSplit && Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
	{
		return false;
	}
	return true;
}

bool UHavenPlayerComponent::CanSplitActiveHand() const
{
	if (!BlackjackHands.IsValidIndex(ActiveHandIndex) || BlackjackHands.Num() >= FHavenCasinoConfig::Get().MaxSplitHands)
	{
		return false;
	}
	const FHavenBJHand& Hand = BlackjackHands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2)
	{
		return false;
	}
	if (!HavenBlackjackRules::CanSplitRanks(Hand.Ranks[0], Hand.Ranks[1]))
	{
		return false;
	}
	if (Hand.Ranks[0] == 1 && Hand.bFromSplit && !FHavenCasinoConfig::Get().bResplitAces)
	{
		return false;
	}
	return true;
}

void UHavenPlayerComponent::PublishBlackjackView(const FString& Status)
{
	FString HandsText;
	for (int32 i = 0; i < BlackjackHands.Num(); ++i)
	{
		const FHavenBJHand& Hand = BlackjackHands[i];
		HandsText += FString::Printf(TEXT("%sHand %d [%d] bet %d%s\n"),
			i == ActiveHandIndex ? TEXT("> ") : TEXT("  "),
			i + 1,
			HavenHandValue(Hand.Ranks),
			Hand.Bet,
			Hand.bDone ? TEXT(" done") : TEXT(""));
	}
	ClientBlackjackView(HandsText, ActiveHandIndex, bInsuranceOpen);
	ClientCasinoStatus(Status);
}

void UHavenPlayerComponent::AdvanceOrFinish(UHavenWalletComponent* Wallet, const FString& Prefix)
{
	for (int32 i = 0; i < BlackjackHands.Num(); ++i)
	{
		if (!BlackjackHands[i].bDone)
		{
			ActiveHandIndex = i;
			SyncActiveHand();
			PublishBlackjackView(Prefix.IsEmpty() ? TEXT("Play the highlighted hand.") : Prefix);
			return;
		}
	}
	FinishBlackjackDealer(Wallet, Prefix);
}

void UHavenPlayerComponent::FinishBlackjackDealer(UHavenWalletComponent* Wallet, const FString& Prefix)
{
	while (HavenHandValue(BlackjackDealer) < 17)
	{
		const FHavenCard Hit = HavenBlackjackRules::DrawCard();
		BlackjackDealer.Add(Hit.Rank);
		BlackjackDealerSuits.Add(Hit.Suit);
	}
	const int32 DealerValue = HavenHandValue(BlackjackDealer);
	bBlackjackLive = false;
	bInsuranceOpen = false;

	FString Line = Prefix;
	for (int32 i = 0; i < BlackjackHands.Num(); ++i)
	{
		const FHavenBJHand& Hand = BlackjackHands[i];
		const int32 PlayerValue = HavenHandValue(Hand.Ranks);
		if (PlayerValue > 21)
		{
			Line += FString::Printf(TEXT(" Hand %d busts."), i + 1);
		}
		else if (DealerValue > 21 || PlayerValue > DealerValue)
		{
			const bool bNatural = !Hand.bFromSplit && PlayerValue == 21 && Hand.Ranks.Num() == 2;
			const int32 Credit = bNatural ? FMath::RoundToInt(Hand.Bet * 2.5f) : Hand.Bet * 2;
			if (Wallet) Wallet->CreditWin(Credit);
			Line += FString::Printf(TEXT(" Hand %d wins %d."), i + 1, Credit);
		}
		else if (PlayerValue == DealerValue)
		{
			if (Wallet) Wallet->CreditWin(Hand.Bet);
			Line += FString::Printf(TEXT(" Hand %d pushes."), i + 1);
		}
		else
		{
			Line += FString::Printf(TEXT(" Hand %d loses."), i + 1);
		}
	}

	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);
	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		if (Bets[i].Id == TEXT("busterBlackjack") && BlackjackSideStakes.IsValidIndex(i) && BlackjackSideStakes[i] > 0 && DealerValue > 21)
		{
			const float Odds = FHavenCasinoConfig::SideBetOdds(TEXT("busterBlackjack"), HavenBlackjackRules::BusterOutcome(BlackjackDealer.Num()));
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(BlackjackSideStakes[i], Odds);
			if (Credit > 0 && Wallet)
			{
				Wallet->CreditWin(Credit);
				Line += FString::Printf(TEXT(" WIN Buster Blackjack paid %d."), Credit);
			}
		}
	}
	ClientCasinoStatus(Line);
}

void UHavenPlayerComponent::ServerBlackjackDeal_Implementation(int32 MainBet, const TArray<int32>& SideStakes)
{
	APlayerController* PC = GetPC();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS);
	if (!Wallet)
	{
		ClientCasinoStatus(TEXT("No wallet."));
		return;
	}

	FText Error;
	if (!Wallet->TryWager(MainBet, Error, ESkyburnProtocolCasinoGame::Blackjack, 0))
	{
		ClientCasinoStatus(Error.ToString());
		return;
	}

	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);
	BlackjackSideStakes.Init(0, Bets.Num());
	int32 RefundOnFail = MainBet;
	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		const int32 Wanted = SideStakes.IsValidIndex(i) ? SideStakes[i] : 0;
		if (Wanted <= 0)
		{
			continue;
		}
		if (!HavenPlaceSideCircle(Wallet, Wanted, BlackjackSideStakes[i], Error))
		{
			Wallet->RefundWager(RefundOnFail);
			for (const int32 Placed : BlackjackSideStakes)
			{
				if (Placed > 0) Wallet->RefundWager(Placed);
			}
			ClientCasinoStatus(Error.ToString());
			return;
		}
		RefundOnFail += BlackjackSideStakes[i];
	}

	const FHavenCard P1 = HavenBlackjackRules::DrawCard();
	const FHavenCard P2 = HavenBlackjackRules::DrawCard();
	const FHavenCard D1 = HavenBlackjackRules::DrawCard();
	const FHavenCard D2 = HavenBlackjackRules::DrawCard();
	BlackjackBet = MainBet;
	BlackjackPlayer = { P1.Rank, P2.Rank };
	BlackjackDealer = { D1.Rank, D2.Rank };
	BlackjackPlayerSuits = { P1.Suit, P2.Suit };
	BlackjackDealerSuits = { D1.Suit, D2.Suit };
	BlackjackHands.Reset();
	FHavenBJHand First;
	First.Ranks = BlackjackPlayer;
	First.Suits = BlackjackPlayerSuits;
	First.Bet = MainBet;
	BlackjackHands.Add(First);
	ActiveHandIndex = 0;
	bBlackjackLive = true;
	bInsuranceOpen = false;
	InsuranceStake = 0;

	FString SideLine;
	SettleImmediateSideBets(Wallet, SideLine);

	const FHavenSideBetDef* Insurance = FHavenCasinoConfig::FindSideBet(TEXT("insurance"));
	if (Insurance && Insurance->bEnabled && D1.Rank == 1)
	{
		bInsuranceOpen = true;
		PublishBlackjackView(FString::Printf(TEXT("Hand %d. Dealer shows Ace. Insurance open.%s"), HavenHandValue(BlackjackPlayer), *SideLine));
		return;
	}

	if (HavenHandValue(BlackjackPlayer) == 21)
	{
		BlackjackHands[0].bDone = true;
		FinishBlackjackDealer(Wallet, FString::Printf(TEXT("Natural 21.%s"), *SideLine));
		return;
	}
	PublishBlackjackView(FString::Printf(TEXT("Hand %d. Dealer shows %d. Hit, stand, double, or split.%s"), HavenHandValue(BlackjackPlayer), D1.Rank == 1 ? 11 : FMath::Min(D1.Rank, 10), *SideLine));
}

void UHavenPlayerComponent::ServerInsurance_Implementation(int32 Amount)
{
	APlayerController* PC = GetPC();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS);
	if (!Wallet || !bBlackjackLive || !bInsuranceOpen)
	{
		ClientCasinoStatus(TEXT("Insurance is closed."));
		return;
	}

	FText Error;
	if (Amount > 0)
	{
		int32 Placed = 0;
		if (!HavenPlaceSideCircle(Wallet, Amount, Placed, Error))
		{
			ClientCasinoStatus(Error.ToString());
			return;
		}
		InsuranceStake = Placed;
		const FHavenCard Up{ BlackjackDealer[0], BlackjackDealerSuits[0] };
		const FHavenCard Hole{ BlackjackDealer[1], BlackjackDealerSuits[1] };
		if (HavenBlackjackRules::IsBlackjack(Up, Hole))
		{
			const float Odds = FHavenCasinoConfig::SideBetOdds(TEXT("insurance"), TEXT("dealerBlackjack"));
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(InsuranceStake, Odds);
			Wallet->CreditWin(Credit);
			bInsuranceOpen = false;
			FinishBlackjackDealer(Wallet, FString::Printf(TEXT("WIN Insurance paid %d."), Credit));
			return;
		}
	}
	bInsuranceOpen = false;
	if (HavenHandValue(BlackjackPlayer) == 21)
	{
		if (BlackjackHands.IsValidIndex(0)) BlackjackHands[0].bDone = true;
		FinishBlackjackDealer(Wallet, TEXT("Natural 21."));
		return;
	}
	PublishBlackjackView(FString::Printf(TEXT("Hand %d. Hit, stand, double, or split."), HavenHandValue(BlackjackPlayer)));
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
	if (!PC || !Table || OpenKind != EHavenPanelKind::CasinoPlay)
	{
		bRouletteMouseDown = false;
		return;
	}
		const bool bDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	if (bDown && !bRouletteMouseDown)
	{
		FHitResult Hit;
		if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
		{
			const FString HitName = Hit.GetComponent() ? Hit.GetComponent()->GetName() : FString();
			if (HitName.StartsWith(TEXT("ChipStack_")))
			{
				SelectedChip = FCString::Atoi(*HitName.Mid(10));
			}
			else
			{
				const FName SpotId = Table->FindSpotFromHit(Hit.GetComponent());
				if (!SpotId.IsNone())
				{
					RequestRouletteBet(SpotId, SelectedChip);
				}
			}
		}
	}
	bRouletteMouseDown = bDown;

	const bool bRight = PC->IsInputKeyDown(EKeys::RightMouseButton);
	if (bRight && !bRouletteRightDown)
	{
		FHitResult Hit;
		if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
		{
			const FName SpotId = Table->FindSpotFromHit(Hit.GetComponent());
			if (!SpotId.IsNone())
			{
				RequestRouletteRemove(SpotId, SelectedChip);
			}
		}
	}
	bRouletteRightDown = bRight;
}

void UHavenPlayerComponent::RequestRouletteRemove(FName SpotId, int32 Amount)
{
	ServerRouletteRemove(ActiveRoulette.Get(), SpotId, Amount);
}

void UHavenPlayerComponent::ServerRouletteRemove_Implementation(AHavenRouletteTableActor* Table, FName SpotId, int32 Amount)
{
	APlayerController* PC = GetPC();
	FText Error;
	if (Table)
	{
		Table->TryRemoveChip(PC ? PC->GetPawn() : nullptr, SpotId, Amount, Error);
	}
	ClientCasinoStatus(Error.ToString());
}

void UHavenPlayerComponent::OpenExchange()
{
	EnsureWidgets();
	if (ExchangeWidget)
	{
		if (OpenKind != EHavenPanelKind::CasinoPlay)
		{
			HideAllPanels();
		}
		else if (ExchangeWidget)
		{
			ExchangeWidget->RemoveFromParent();
		}
		ExchangeWidget->RefreshFromPlayer();
		ExchangeWidget->AddToViewport(40);
		ExchangeWidget->SetKeyboardFocus();
		OpenKind = EHavenPanelKind::Exchange;
		ApplyCursor(true);
	}
}

void UHavenPlayerComponent::RequestExchange(bool bCashOut, int32 Denomination, int32 Count)
{
	ServerExchange(bCashOut, Denomination, Count);
}

void UHavenPlayerComponent::ServerExchange_Implementation(bool bCashOut, int32 Denomination, int32 Count)
{
	APlayerController* PC = GetPC();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	FText Error;
	if (!Bag)
	{
		ClientCasinoStatus(TEXT("No chip bag."));
		return;
	}
	if (bCashOut)
	{
		Bag->CashChips(Denomination, Count, Error);
	}
	else
	{
		Bag->BuyChips(Denomination, Count, Error);
	}
	ClientCasinoStatus(Error.IsEmpty() ? TEXT("Exchange complete.") : Error.ToString());
}

AHavenStationActor* UHavenPlayerComponent::FindNearbyCasinoStation() const
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || !GetWorld())
	{
		return nullptr;
	}
	AHavenStationActor* Best = nullptr;
	float BestDist = HavenInteract::InteractRangeCm + 80.f;
	for (TActorIterator<AHavenStationActor> It(GetWorld()); It; ++It)
	{
		AHavenStationActor* Station = *It;
		if (!Station)
		{
			continue;
		}
		const bool bCasino = Station->StationKind == EHavenStationKind::RouletteTable
			|| Station->StationKind == EHavenStationKind::CasinoTable
			|| Station->StationKind == EHavenStationKind::SlotMachine
			|| Station->StationKind == EHavenStationKind::CasinoDealer;
		if (!bCasino)
		{
			continue;
		}
		const float Dist = FVector::Dist(Pawn->GetActorLocation(), Station->GetActorLocation());
		if (Dist <= BestDist)
		{
			BestDist = Dist;
			Best = Station;
		}
	}
	return Best;
}

void UHavenPlayerComponent::TickExchangeKey()
{
	APlayerController* PC = GetPC();
	if (!PC || (OpenKind != EHavenPanelKind::None && OpenKind != EHavenPanelKind::CasinoPlay))
	{
		bExchangeKeyDown = PC && PC->IsInputKeyDown(EKeys::F);
		return;
	}
	const bool bDown = PC->IsInputKeyDown(EKeys::F);
	if (bDown && !bExchangeKeyDown && FindNearbyCasinoStation())
	{
		OpenExchange();
	}
	bExchangeKeyDown = bDown;
}

void UHavenPlayerComponent::EnterRouletteCamera(AHavenRouletteTableActor* Table)
{
	APlayerController* PC = GetPC();
	if (!PC || !Table || !GetWorld())
	{
		return;
	}
	if (!RouletteCamera.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		RouletteCamera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Table->GetLayoutCameraLocation(), FRotator(-90.f, 0.f, 0.f), Params);
	}
	if (RouletteCamera.IsValid())
	{
		PC->SetViewTarget(RouletteCamera.Get());
	}
}

void UHavenPlayerComponent::LeaveRouletteCamera()
{
	APlayerController* PC = GetPC();
	if (PC && PC->GetPawn())
	{
		PC->SetViewTarget(PC->GetPawn());
	}
	if (RouletteCamera.IsValid())
	{
		RouletteCamera->Destroy();
		RouletteCamera.Reset();
	}
}

void UHavenPlayerComponent::TickRouletteHover()
{
	APlayerController* PC = GetPC();
	AHavenRouletteTableActor* Table = ActiveRoulette.Get();
	if (!PC || !Table || OpenKind != EHavenPanelKind::CasinoPlay)
	{
		return;
	}
	FHitResult Hit;
	FName SpotId = NAME_None;
	if (PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit))
	{
		SpotId = Table->FindSpotFromHit(Hit.GetComponent());
	}
	Table->HighlightSpot(SpotId);
}

void UHavenPlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bDevBlackjackChipsGranted)
	{
		if (APlayerController* DevPC = GetPC())
		{
			if (DevPC->GetPawn()) GrantDevBlackjackChips();
		}
	}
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
	TickRouletteHover();
	TickCasinoClick();
	TickExchangeKey();
	if (ActiveRoulette.IsValid() && RouletteCamera.IsValid() && OpenKind == EHavenPanelKind::CasinoPlay)
	{
		const bool bSpin = ActiveRoulette->GetPhase() == EHavenRoulettePhase::Spinning;
		RouletteCamera->SetActorLocation(bSpin ? ActiveRoulette->GetWheelCameraLocation() : ActiveRoulette->GetLayoutCameraLocation());
		RouletteCamera->SetActorRotation(bSpin ? FRotator(-25.f, 90.f, 0.f) : FRotator(-90.f, 0.f, 0.f));
	}
}


static void SetCasinoCombatHudHidden(UWorld* World, bool bHidden)
{
	if (!World) return;
	const ESlateVisibility Vis = bHidden ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;
	TArray<UUserWidget*> Found;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, USkyburnProtocolHUDWidget::StaticClass(), false);
	for (UUserWidget* W : Found)
	{
		if (W) W->SetVisibility(Vis);
	}
	Found.Reset();
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, USkyburnProtocolShipHUDWidget::StaticClass(), false);
	for (UUserWidget* W : Found)
	{
		if (W) W->SetVisibility(Vis);
	}
}

void UHavenPlayerComponent::EnterCasinoSeat(AHavenStationActor* Station)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!PC || !Pawn || !Station || !GetWorld())
	{
		return;
	}
	if (!bCasinoSeated)
	{
		SavedCasinoPawn = Pawn->GetActorTransform();
		bCasinoSeated = true;
	}
	SetCasinoCombatHudHidden(GetWorld(), true);
	if (Station->IsA<AHavenBlackjackTableActor>() || Station->IsA<AHavenSlotMachineActor>())
	{
		// Keep the player where they stood and hide them from the casino camera.
		if (!HiddenCasinoPawn && !Pawn->IsHidden())
		{
			HiddenCasinoPawn = Pawn;
			Pawn->SetActorHiddenInGame(true);
		}
	}
	else
	{
		Pawn->SetActorLocation(Station->GetActorLocation() + Station->GetActorForwardVector() * -70.f + FVector(0.f, 0.f, 40.f));
	}
	bCasinoExitKeyDown = PC->IsInputKeyDown(EKeys::E);
	CasinoExitHoldTime = 0.f;
	bCasinoExitArmed = !bCasinoExitKeyDown;
	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->DisableMovement();
		}
	}

	if (AHavenRouletteTableActor* Table = Cast<AHavenRouletteTableActor>(Station))
	{
		EnterRouletteCamera(Table);
		return;
	}

	FVector CamLoc = Station->GetActorLocation() + FVector(-90.f, 0.f, 110.f);
	FRotator CamRot = (Station->GetActorLocation() - CamLoc).Rotation();
	if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
	{
		CamLoc = Blackjack->GetSeatCameraLocation();
		CamRot = Blackjack->GetSeatCameraRotation();
	}
	else if (AHavenSlotMachineActor* Slots = Cast<AHavenSlotMachineActor>(Station))
	{
		CamLoc = Slots->GetSeatCameraLocation();
		CamRot = Slots->GetSeatCameraRotation();
	}
	else if (AHavenCasinoTableActor* Dice = Cast<AHavenCasinoTableActor>(Station))
	{
		CamLoc = Dice->GetSeatCameraLocation();
		CamRot = Dice->GetSeatCameraRotation();
	}

	if (!RouletteCamera.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		RouletteCamera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CamLoc, CamRot, Params);
	}
	if (RouletteCamera.IsValid())
	{
		RouletteCamera->SetActorLocationAndRotation(CamLoc, CamRot);
		PC->SetViewTargetWithBlend(RouletteCamera.Get(), 0.45f);
	}
}

void UHavenPlayerComponent::LeaveCasinoSeat()
{
	if (HiddenCasinoPawn)
	{
		HiddenCasinoPawn->SetActorHiddenInGame(false);
		HiddenCasinoPawn = nullptr;
	}
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (Pawn && bCasinoSeated)
	{
		Pawn->SetActorTransform(SavedCasinoPawn);
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->SetMovementMode(MOVE_Walking);
			}
		}
	}
	bCasinoSeated = false;
	SetCasinoCombatHudHidden(GetWorld(), false);
	LeaveRouletteCamera();
	if (PC && Pawn)
	{
		PC->SetViewTargetWithBlend(Pawn, 0.35f);
	}
}

void UHavenPlayerComponent::WalkAwayFromCasino()
{
	if (ActiveCasino.IsValid())
	{
		ServerLeaveCasino(ActiveCasino.Get());
	}
	LeaveCasinoSeat();
}

void UHavenPlayerComponent::ServerLeaveCasino_Implementation(AHavenStationActor* Station)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Station || !Pawn)
	{
		return;
	}
	if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
	{
		Blackjack->Leave(Pawn);
	}
	else if (AHavenSlotMachineActor* Slots = Cast<AHavenSlotMachineActor>(Station))
	{
		Slots->Leave(Pawn);
	}
	else if (AHavenCasinoTableActor* Dice = Cast<AHavenCasinoTableActor>(Station))
	{
		Dice->Leave(Pawn);
	}
	// Roulette bets already on the layout resolve with the shared spin.
}

void UHavenPlayerComponent::ServerCasinoWorldClick_Implementation(AHavenStationActor* Station, FName HitId, int32 Chip, bool bRemove)
{
	APlayerController* PC = GetPC();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Station || !Pawn)
	{
		return;
	}
	if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
	{
		Blackjack->HandleWorldClick(Pawn, HitId, Chip, bRemove);
		ClientCasinoStatus(Blackjack->GetTableStatus());
	}
	else if (AHavenSlotMachineActor* Slots = Cast<AHavenSlotMachineActor>(Station))
	{
		Slots->HandleWorldClick(Pawn, HitId);
	}
	else if (AHavenCasinoTableActor* Dice = Cast<AHavenCasinoTableActor>(Station))
	{
		Dice->HandleWorldClick(Pawn, HitId, Chip);
	}
}

void UHavenPlayerComponent::TickCasinoClick()
{
	APlayerController* PC = GetPC();
	AHavenStationActor* Station = ActiveCasino.Get();
	if (PC && PC->IsInputKeyDown(EKeys::LeftMouseButton))
	{
		UE_LOG(LogTemp, Warning, TEXT("BJCLICK tick mouse down station=%s open=%d roulette=%d"),
			*GetNameSafe(Station), static_cast<int32>(OpenKind), ActiveRoulette.IsValid() ? 1 : 0);
	}
	if (!PC || !Station || OpenKind != EHavenPanelKind::CasinoPlay || ActiveRoulette.IsValid())
	{
		bCasinoMouseDown = false;
		bCasinoRightDown = false;
		return;
	}

	auto HitIdFromCursor = [&]() -> FName
	{
		FVector Origin, Direction;
		if (!PC->DeprojectMousePositionToWorld(Origin, Direction))
		{
			return NAME_None;
		}
		const FVector End = Origin + Direction * 3000.f;
		float BestDistance = TNumericLimits<float>::Max();
		FName Best = NAME_None;
		TArray<UPrimitiveComponent*> Components;
		Station->GetComponents<UPrimitiveComponent>(Components);
		for (UPrimitiveComponent* Comp : Components)
		{
			if (!Comp || !Comp->IsQueryCollisionEnabled()) continue;
			FName Id = NAME_None;
			if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station)) Id = Blackjack->FindHitId(Comp);
			else if (AHavenSlotMachineActor* Slots = Cast<AHavenSlotMachineActor>(Station)) Id = Slots->FindHitId(Comp);
			else if (AHavenCasinoTableActor* Dice = Cast<AHavenCasinoTableActor>(Station)) Id = Dice->FindHitId(Comp);
			if (Id.IsNone()) continue;

			FBox Bounds(ForceInit);
			if (const UBoxComponent* Box = Cast<UBoxComponent>(Comp))
			{
				const FVector Extent = Box->GetUnscaledBoxExtent();
				Bounds = FBox(-Extent, Extent);
			}
			else if (const UStaticMeshComponent* StaticMesh = Cast<UStaticMeshComponent>(Comp))
			{
				if (StaticMesh->GetStaticMesh()) Bounds = StaticMesh->GetStaticMesh()->GetBoundingBox();
			}
			if (!Bounds.IsValid) continue;
			const FTransform& Transform = Comp->GetComponentTransform();
			const FVector LocalStart = Transform.InverseTransformPosition(Origin);
			const FVector LocalEnd = Transform.InverseTransformPosition(End);
			FVector HitLocation, HitNormal;
			float HitTime = 0.f;
			if (FMath::LineExtentBoxIntersection(Bounds, LocalStart, LocalEnd, FVector::ZeroVector, HitLocation, HitNormal, HitTime))
			{
				const float Distance = HitTime * 3000.f;
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					Best = Id;
				}
			}
		}
		return Best;
	};

	const bool bExit = PC->IsInputKeyDown(EKeys::E);
	bool bLeave = bExit && !bCasinoExitKeyDown;
	bCasinoExitKeyDown = bExit;
	if (Station->IsA<AHavenBlackjackTableActor>())
	{
		// The initial press that opened the table must be released before a new hold starts.
		if (!bExit)
		{
			CasinoExitHoldTime = 0.f;
			bCasinoExitArmed = true;
		}
		else if (bCasinoExitArmed)
		{
			CasinoExitHoldTime += GetWorld()->GetDeltaSeconds();
		}
		bLeave = bExit && bCasinoExitArmed && CasinoExitHoldTime >= 1.f;
	}
	if (bLeave)
	{
		CasinoExitHoldTime = 0.f;
		bCasinoExitArmed = false;
		CloseOpenUi();
		return;
	}
	if (Station->IsA<AHavenBlackjackTableActor>())
	{
		if (PC->WasInputKeyJustPressed(EKeys::H))
		{
			ServerCasinoWorldClick(Station, TEXT("Btn_Hit"), SelectedChip, false);
		}
		else if (PC->WasInputKeyJustPressed(EKeys::K))
		{
			ServerCasinoWorldClick(Station, TEXT("Btn_Stand"), SelectedChip, false);
		}
	}

		if (Station->IsA<AHavenBlackjackTableActor>())
	{
		const int32 Denoms[] = { 1000, 5000, 10000, 25000, 50000, 100000 };
		int32 Step = 0;
		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) Step = 1;
		else if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) Step = -1;
		if (Step != 0)
		{
			int32 Index = 0;
			for (int32 i = 0; i < 6; ++i) if (Denoms[i] == SelectedChip) Index = i;
			Index = (Index + Step + 6) % 6;
			SelectedChip = Denoms[Index];
			if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
			{
				Blackjack->SetSelectedChipVisual(SelectedChip);
			}
		}
	}
const bool bDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	if (bDown && !bCasinoMouseDown)
	{
		const FName HitId = HitIdFromCursor();
		float MouseX = 0.f, MouseY = 0.f;
		PC->GetMousePosition(MouseX, MouseY);
		FHitResult CursorHit;
		const bool bTrace = PC->GetHitResultUnderCursor(ECC_Visibility, true, CursorHit);
		UE_LOG(LogTemp, Warning, TEXT("BJCLICK down mouse=(%.0f,%.0f) hitId=%s trace=%d comp=%s actor=%s channel=Visibility open=%d station=%s selected=%d"),
			MouseX, MouseY, *HitId.ToString(), bTrace ? 1 : 0,
			CursorHit.GetComponent() ? *CursorHit.GetComponent()->GetName() : TEXT("none"),
			CursorHit.GetActor() ? *CursorHit.GetActor()->GetName() : TEXT("none"),
			static_cast<int32>(OpenKind), *GetNameSafe(Station), SelectedChip);
		if (AHavenBlackjackTableActor* BJ = Cast<AHavenBlackjackTableActor>(Station))
		{
			FVector Origin, Direction;
			if (PC->DeprojectMousePositionToWorld(Origin, Direction))
			{
				const FVector End = Origin + Direction * 3000.f;
				TArray<UPrimitiveComponent*> Components;
				Station->GetComponents<UPrimitiveComponent>(Components);
				for (UPrimitiveComponent* Comp : Components)
				{
					if (!Comp) continue;
					const FName Id = BJ->FindHitId(Comp);
					if (Id.IsNone() || !Id.ToString().StartsWith(TEXT("PlayerChip"))) continue;
					FBox Bounds(ForceInit);
					if (const UBoxComponent* Box = Cast<UBoxComponent>(Comp))
					{
						Bounds = FBox(-Box->GetUnscaledBoxExtent(), Box->GetUnscaledBoxExtent());
					}
					else if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(Comp))
					{
						if (SMC->GetStaticMesh()) Bounds = SMC->GetStaticMesh()->GetBoundingBox();
					}
					const FTransform& Transform = Comp->GetComponentTransform();
					FVector HitLocation, HitNormal;
					float HitTime = 0.f;
					const bool bHit = Bounds.IsValid && FMath::LineExtentBoxIntersection(Bounds, Transform.InverseTransformPosition(Origin), Transform.InverseTransformPosition(End), FVector::ZeroVector, HitLocation, HitNormal, HitTime);
					const FVector Rel = Comp->GetRelativeLocation();
					UE_LOG(LogTemp, Warning, TEXT("BJCLICK chipcomp=%s id=%s query=%d hit=%d time=%.3f rel=(%.1f,%.1f,%.1f)"),
						*Comp->GetName(), *Id.ToString(), Comp->IsQueryCollisionEnabled() ? 1 : 0, bHit ? 1 : 0, HitTime, Rel.X, Rel.Y, Rel.Z);
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("BJCLICK deproject failed"));
			}
		}
		if (!HitId.IsNone())
		{
			const FString Name = HitId.ToString();
			if (Name.StartsWith(TEXT("PlayerChip_")) || (Name.StartsWith(TEXT("ChipStack_")) && !Station->IsA<AHavenBlackjackTableActor>()))
			{
				SelectedChip = FCString::Atoi(*Name.Mid(Name.StartsWith(TEXT("PlayerChip_")) ? 11 : 10));
				if (AHavenBlackjackTableActor* Blackjack = Cast<AHavenBlackjackTableActor>(Station))
				{
					Blackjack->SetSelectedChipVisual(SelectedChip);
				}
			}
			else
			{
				ServerCasinoWorldClick(Station, HitId, SelectedChip, false);
			}
		}
	}
	bCasinoMouseDown = bDown;

	const bool bRight = PC->IsInputKeyDown(EKeys::RightMouseButton);
	if (bRight && !bCasinoRightDown)
	{
		const FName HitId = HitIdFromCursor();
		if (!HitId.IsNone())
		{
			ServerCasinoWorldClick(Station, HitId, SelectedChip, true);
		}
	}
	bCasinoRightDown = bRight;
}
