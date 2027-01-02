// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenBlackjackTableActor.h"
#include "Haven/HavenBlackjackRules.h"
#include "Haven/HavenCasinoClick.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenChipBagComponent.h"
#include "Haven/HavenMeshUtil.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenWalletComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

AHavenBlackjackTableActor::AHavenBlackjackTableActor()
{
	StationKind = EHavenStationKind::CasinoTable;
	DisplayName = FText::FromString(TEXT("Blackjack"));
	PromptAction = FText::FromString(TEXT("Play"));
	TableText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TableText"));
	TableText->SetupAttachment(Mesh);
	TableText->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	TableText->SetHorizontalAlignment(EHTA_Center);
	TableText->SetWorldSize(12.f);
	TableText->SetTextRenderColor(FColor::White);
	TableText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHavenBlackjackTableActor::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* Real = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_BlackjackTable.SM_Haven_BlackjackTable")))
	{
		Mesh->SetStaticMesh(Real);
		Mesh->SetRelativeScale3D(FVector::OneVector);
	}
	else
	{
		HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(2.2f, 1.3f, 0.18f), FLinearColor(0.05f, 0.28f, 0.14f));
	}
	BuildTable();
	StatusLine = TEXT("Place a main bet. The shoe deals.");
	RefreshFelt();
}

void AHavenBlackjackTableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHavenBlackjackTableActor, Phase);
	DOREPLIFETIME(AHavenBlackjackTableActor, StatusLine);
	DOREPLIFETIME(AHavenBlackjackTableActor, MainBet);
	DOREPLIFETIME(AHavenBlackjackTableActor, PlayerValue);
	DOREPLIFETIME(AHavenBlackjackTableActor, DealerShown);
}

void AHavenBlackjackTableActor::BuildTable()
{
	if (ClickTargets.Num() > 0)
	{
		return;
	}

	const TArray<FHavenSideBetDef> Sides = FHavenCasinoConfig::EnabledSideBets(false);
	SideIds.Reset();
	ClickTargets.Add(TEXT("BetCircle_0_main"), HavenEnsureClickBox(this, Mesh, TEXT("BetCircle_0_main"), FVector(40.f, 0.f, 16.f), FVector(16.f, 16.f, 4.f)));
	for (int32 i = 0; i < Sides.Num(); ++i)
	{
		SideIds.Add(Sides[i].Id);
		const FName Circle = *FString::Printf(TEXT("BetCircle_0_%s"), *Sides[i].Id.ToString());
		const float X = -70.f + (i % 5) * 28.f;
		const float Y = (i < 5) ? -42.f : 42.f;
		ClickTargets.Add(Circle, HavenEnsureClickBox(this, Mesh, Circle, FVector(X, Y, 16.f), FVector(10.f, 10.f, 4.f)));
	}

	const TCHAR* Buttons[] = { TEXT("Btn_Hit"), TEXT("Btn_Stand"), TEXT("Btn_Double"), TEXT("Btn_Split"), TEXT("Btn_Insurance") };
	for (int32 i = 0; i < 5; ++i)
	{
		ClickTargets.Add(Buttons[i], HavenEnsureClickBox(this, Mesh, Buttons[i], FVector(-80.f + i * 32.f, 70.f, 18.f), FVector(12.f, 8.f, 4.f)));
	}

	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Blackjack);
	for (int32 i = 0; i < Denoms.Num(); ++i)
	{
		const FName StackId = *FString::Printf(TEXT("ChipStack_%d"), Denoms[i]);
		UStaticMeshComponent* Stack = HavenEnsureChipMesh(this, Mesh, StackId, FVector(90.f, -50.f + i * 16.f, 18.f), HavenChipColor(Denoms[i]));
		ChipStacks.Add(Stack);
		ClickTargets.Add(StackId, Stack);
	}
	SideStakes.Init(0, SideIds.Num());
}

FName AHavenBlackjackTableActor::FindHitId(const UPrimitiveComponent* HitComp) const
{
	if (!HitComp)
	{
		return NAME_None;
	}
	for (const TPair<FName, TObjectPtr<UPrimitiveComponent>>& Pair : ClickTargets)
	{
		if (Pair.Value == HitComp)
		{
			return Pair.Key;
		}
	}
	return NAME_None;
}

void AHavenBlackjackTableActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->EngageCasino(this);
		}
	}
}

void AHavenBlackjackTableActor::Sit(APawn* Pawn)
{
	if (!HasAuthority() || !Pawn)
	{
		return;
	}
	if (Occupant.IsValid() && Occupant.Get() != Pawn && Phase != EHavenBlackjackPhase::Betting)
	{
		return;
	}
	Occupant = Pawn;
}

bool AHavenBlackjackTableActor::IsOccupiedBy(const APawn* Pawn) const
{
	return Pawn && Occupant.Get() == Pawn;
}

UHavenWalletComponent* AHavenBlackjackTableActor::WalletOf(APawn* Pawn) const
{
	return UHavenWalletComponent::FindOrAdd(Pawn ? Pawn->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
}

int32 AHavenBlackjackTableActor::HandValue(const TArray<int32>& Ranks) const
{
	return HavenBlackjackRules::BestTotal(Ranks);
}

void AHavenBlackjackTableActor::Leave(APawn* Pawn)
{
	if (!HasAuthority() || !Pawn)
	{
		return;
	}
	if (Occupant.IsValid() && Occupant.Get() != Pawn)
	{
		return;
	}
	if (Phase == EHavenBlackjackPhase::Betting && MainBet <= 0)
	{
		Occupant.Reset();
		return;
	}
	if (Phase == EHavenBlackjackPhase::Betting && MainBet > 0)
	{
		DealIfReady();
	}
	if (Phase == EHavenBlackjackPhase::Insurance || Phase == EHavenBlackjackPhase::Playing)
	{
		AutoStandAndResolve(Pawn);
	}
	Occupant.Reset();
}

void AHavenBlackjackTableActor::AutoStandAndResolve(APawn* Pawn)
{
	UHavenWalletComponent* Wallet = WalletOf(Pawn);
	bInsuranceOpen = false;
	for (FHavenTableHand& Hand : Hands)
	{
		Hand.bDone = true;
	}
	ResolveDealer(Wallet);
}

bool AHavenBlackjackTableActor::HandleWorldClick(APawn* Pawn, FName HitId, int32 SelectedChip, bool bRemove)
{
	if (!HasAuthority() || !Pawn || HitId.IsNone())
	{
		return false;
	}
	Sit(Pawn);
	if (Phase == EHavenBlackjackPhase::Resolved)
	{
		Phase = EHavenBlackjackPhase::Betting;
		StatusLine = TEXT("Place a main bet. The shoe deals.");
		PlayerValue = 0;
		DealerShown = 0;
	}
	const FString Id = HitId.ToString();
	if (Id.StartsWith(TEXT("ChipStack_")))
	{
		return true;
	}

	UHavenWalletComponent* Wallet = WalletOf(Pawn);
	if (!Wallet)
	{
		StatusLine = TEXT("No wallet.");
		return false;
	}

	if (Phase == EHavenBlackjackPhase::Betting && Id.StartsWith(TEXT("BetCircle_0_")))
	{
		const FString BetId = Id.Mid(12);
		FText Error;
		if (BetId == TEXT("main"))
		{
			if (bRemove)
			{
				if (MainBet <= 0)
				{
					return false;
				}
				const int32 Refund = FMath::Min(SelectedChip > 0 ? SelectedChip : MainBet, MainBet);
				Wallet->RefundWager(Refund);
				MainBet -= Refund;
				DealCountdown = MainBet > 0 ? FHavenCasinoConfig::Get().BlackjackAutoDealSeconds : -1.f;
			}
			else if (Wallet->TryWager(SelectedChip, Error, ESkyburnProtocolCasinoGame::Blackjack, MainBet))
			{
				MainBet += SelectedChip;
				DealCountdown = FHavenCasinoConfig::Get().BlackjackAutoDealSeconds;
			}
			else
			{
				StatusLine = Error.ToString();
			}
		}
		else
		{
			const int32 Index = SideIds.IndexOfByKey(FName(*BetId));
			if (!SideStakes.IsValidIndex(Index))
			{
				return false;
			}
			if (bRemove)
			{
				if (SideStakes[Index] <= 0)
				{
					return false;
				}
				const int32 Refund = FMath::Min(SelectedChip > 0 ? SelectedChip : SideStakes[Index], SideStakes[Index]);
				Wallet->RefundWager(Refund);
				SideStakes[Index] -= Refund;
			}
			else if (Wallet->TrySideBet(SelectedChip, Error, SideStakes[Index]))
			{
				SideStakes[Index] += SelectedChip;
			}
			else
			{
				StatusLine = Error.ToString();
			}
		}
		RefreshFelt();
		return true;
	}

	if (Phase == EHavenBlackjackPhase::Insurance && HitId == TEXT("Btn_Stand"))
	{
		bInsuranceOpen = false;
		if (HandValue(PlayerRanks) == 21)
		{
			Hands[0].bDone = true;
			ResolveDealer(Wallet);
			return true;
		}
		Phase = EHavenBlackjackPhase::Playing;
		StatusLine = TEXT("Hit, stand, double, or split.");
		RefreshFelt();
		return true;
	}

	if (HitId == TEXT("Btn_Insurance") && Phase == EHavenBlackjackPhase::Insurance)
	{
		FText Error;
		const int32 Half = FMath::Max(1000, (MainBet / 2 / 1000) * 1000);
		if (Half > 0 && Wallet->TrySideBet(FMath::Min(Half, FHavenCasinoConfig::BlackjackSideBets().MaxBet), Error, 0))
		{
			InsuranceStake = FMath::Min(Half, FHavenCasinoConfig::BlackjackSideBets().MaxBet);
		}
		bInsuranceOpen = false;
		const FHavenCard Up{ DealerRanks[0], DealerSuits[0] };
		const FHavenCard Hole{ DealerRanks[1], DealerSuits[1] };
		if (InsuranceStake > 0 && HavenBlackjackRules::IsBlackjack(Up, Hole))
		{
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(InsuranceStake, FHavenCasinoConfig::SideBetOdds(TEXT("insurance"), TEXT("dealerBlackjack")));
			Wallet->CreditWin(Credit);
			ResolveDealer(Wallet);
			return true;
		}
		if (HandValue(PlayerRanks) == 21)
		{
			Hands[0].bDone = true;
			ResolveDealer(Wallet);
			return true;
		}
		Phase = EHavenBlackjackPhase::Playing;
		StatusLine = TEXT("Hit, stand, double, or split.");
		RefreshFelt();
		return true;
	}

	if (Phase != EHavenBlackjackPhase::Playing || !Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}

	FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (HitId == TEXT("Btn_Hit") && CanHit())
	{
		const FHavenCard Card = HavenBlackjackRules::DrawCard();
		Hand.Ranks.Add(Card.Rank);
		Hand.Suits.Add(Card.Suit);
		PlayerRanks = Hand.Ranks;
		if (HandValue(Hand.Ranks) >= 21)
		{
			Hand.bDone = true;
		}
	}
	else if (HitId == TEXT("Btn_Stand"))
	{
		Hand.bDone = true;
	}
	else if (HitId == TEXT("Btn_Double") && CanDouble())
	{
		FText Error;
		if (!Wallet->TryHandWager(Hand.Bet, Error, Hand.Bet * 2))
		{
			StatusLine = Error.ToString();
			RefreshFelt();
			return false;
		}
		Hand.Bet *= 2;
		MainBet = Hand.Bet;
		Hand.bDoubled = true;
		const FHavenCard Card = HavenBlackjackRules::DrawCard();
		Hand.Ranks.Add(Card.Rank);
		Hand.Suits.Add(Card.Suit);
		Hand.bDone = true;
		PlayerRanks = Hand.Ranks;
	}
	else if (HitId == TEXT("Btn_Split") && CanSplit())
	{
		FText Error;
		if (!Wallet->TryHandWager(Hand.Bet, Error, Hand.Bet))
		{
			StatusLine = Error.ToString();
			RefreshFelt();
			return false;
		}
		FHavenTableHand NewHand;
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
		if (Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
		{
			Hand.bDone = true;
			NewHand.bDone = true;
		}
		Hands.Insert(NewHand, ActiveHandIndex + 1);
		PlayerRanks = Hand.Ranks;
	}
	else
	{
		return false;
	}

	bool bAnyOpen = false;
	for (int32 i = 0; i < Hands.Num(); ++i)
	{
		if (!Hands[i].bDone)
		{
			ActiveHandIndex = i;
			PlayerRanks = Hands[i].Ranks;
			bAnyOpen = true;
			break;
		}
	}
	if (!bAnyOpen)
	{
		ResolveDealer(Wallet);
	}
	else
	{
		StatusLine = FString::Printf(TEXT("Hand %d  value %d"), ActiveHandIndex + 1, HandValue(PlayerRanks));
		RefreshFelt();
	}
	return true;
}

bool AHavenBlackjackTableActor::CanHit() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.bDoubled)
	{
		return false;
	}
	if (Hand.bFromSplit && Hand.Ranks.Num() > 0 && Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
	{
		return false;
	}
	return HandValue(Hand.Ranks) < 21;
}

bool AHavenBlackjackTableActor::CanDouble() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2)
	{
		return false;
	}
	if (Hand.bFromSplit && !FHavenCasinoConfig::Get().bDoubleAfterSplit)
	{
		return false;
	}
	return true;
}

bool AHavenBlackjackTableActor::CanSplit() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex) || Hands.Num() >= FHavenCasinoConfig::Get().MaxSplitHands)
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2 || !HavenBlackjackRules::CanSplitRanks(Hand.Ranks[0], Hand.Ranks[1]))
	{
		return false;
	}
	if (Hand.Ranks[0] == 1 && Hand.bFromSplit && !FHavenCasinoConfig::Get().bResplitAces)
	{
		return false;
	}
	return true;
}

void AHavenBlackjackTableActor::DealIfReady()
{
	if (!HasAuthority() || Phase != EHavenBlackjackPhase::Betting || MainBet <= 0 || !Occupant.IsValid())
	{
		return;
	}
	DealCountdown = -1.f;
	const FHavenCard P1 = HavenBlackjackRules::DrawCard();
	const FHavenCard P2 = HavenBlackjackRules::DrawCard();
	const FHavenCard D1 = HavenBlackjackRules::DrawCard();
	const FHavenCard D2 = HavenBlackjackRules::DrawCard();
	PlayerRanks = { P1.Rank, P2.Rank };
	PlayerSuits = { P1.Suit, P2.Suit };
	DealerRanks = { D1.Rank, D2.Rank };
	DealerSuits = { D1.Suit, D2.Suit };
	Hands.Reset();
	FHavenTableHand First;
	First.Ranks = PlayerRanks;
	First.Suits = PlayerSuits;
	First.Bet = MainBet;
	Hands.Add(First);
	ActiveHandIndex = 0;
	PlayerValue = HandValue(PlayerRanks);
	DealerShown = D1.Rank == 1 ? 11 : FMath::Min(D1.Rank, 10);

	UHavenWalletComponent* Wallet = WalletOf(Occupant.Get());
	SettleSideBets(Wallet);

	const FHavenSideBetDef* Insurance = FHavenCasinoConfig::FindSideBet(TEXT("insurance"));
	if (Insurance && Insurance->bEnabled && D1.Rank == 1)
	{
		Phase = EHavenBlackjackPhase::Insurance;
		bInsuranceOpen = true;
		StatusLine = TEXT("Dealer shows Ace. Insurance or play on.");
		RefreshFelt();
		return;
	}
	if (PlayerValue == 21)
	{
		Hands[0].bDone = true;
		ResolveDealer(Wallet);
		return;
	}
	Phase = EHavenBlackjackPhase::Playing;
	StatusLine = FString::Printf(TEXT("You %d. Dealer shows %d."), PlayerValue, DealerShown);
	RefreshFelt();
}

void AHavenBlackjackTableActor::SettleSideBets(UHavenWalletComponent* Wallet)
{
	if (!Wallet || PlayerRanks.Num() < 2 || DealerRanks.Num() < 1)
	{
		return;
	}
	const FHavenCard P1{ PlayerRanks[0], PlayerSuits[0] };
	const FHavenCard P2{ PlayerRanks[1], PlayerSuits[1] };
	const FHavenCard Up{ DealerRanks[0], DealerSuits[0] };
	const FHavenCard Hole{ DealerRanks.IsValidIndex(1) ? DealerRanks[1] : 1, DealerSuits.IsValidIndex(1) ? DealerSuits[1] : 0 };
	const bool bDealerBJ = DealerRanks.Num() >= 2 && HavenBlackjackRules::IsBlackjack(Up, Hole);
	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);

	auto Pay = [&](int32 Index, FName Outcome)
	{
		if (!SideStakes.IsValidIndex(Index) || SideStakes[Index] <= 0 || !Bets.IsValidIndex(Index) || Outcome.IsNone())
		{
			return;
		}
		const int32 Credit = HavenBlackjackRules::CreditFromOdds(SideStakes[Index], FHavenCasinoConfig::SideBetOdds(Bets[Index].Id, Outcome));
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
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
			int32 Credit = 0;
			if (SideStakes.IsValidIndex(i))
			{
				if (OddsA > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(SideStakes[i], OddsA);
				if (OddsB > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(SideStakes[i], OddsB);
			}
			if (Credit > 0) Wallet->CreditWin(Credit);
		}
		else if (Id == TEXT("luckyLucky")) Pay(i, HavenBlackjackRules::LuckyLuckyOutcome(P1, P2, Up));
		else if (Id == TEXT("hot3")) Pay(i, HavenBlackjackRules::Hot3Outcome(P1, P2, Up));
	}
}

void AHavenBlackjackTableActor::ResolveDealer(UHavenWalletComponent* Wallet)
{
	while (HandValue(DealerRanks) < 17)
	{
		const FHavenCard Hit = HavenBlackjackRules::DrawCard();
		DealerRanks.Add(Hit.Rank);
		DealerSuits.Add(Hit.Suit);
	}
	const int32 DealerValue = HandValue(DealerRanks);
	FString Line = FString::Printf(TEXT("Dealer %d."), DealerValue);
	for (int32 i = 0; i < Hands.Num(); ++i)
	{
		const FHavenTableHand& Hand = Hands[i];
		const int32 Value = HandValue(Hand.Ranks);
		if (Value > 21)
		{
			Line += FString::Printf(TEXT(" Hand %d busts."), i + 1);
		}
		else if (DealerValue > 21 || Value > DealerValue)
		{
			const bool bNatural = !Hand.bFromSplit && Value == 21 && Hand.Ranks.Num() == 2;
			const int32 Credit = bNatural ? FMath::RoundToInt(Hand.Bet * 2.5f) : Hand.Bet * 2;
			if (Wallet) Wallet->CreditWin(Credit);
			Line += FString::Printf(TEXT(" Hand %d wins %d."), i + 1, Credit);
		}
		else if (Value == DealerValue)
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
		if (Bets[i].Id == TEXT("busterBlackjack") && SideStakes.IsValidIndex(i) && SideStakes[i] > 0 && DealerValue > 21)
		{
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(SideStakes[i], FHavenCasinoConfig::SideBetOdds(TEXT("busterBlackjack"), HavenBlackjackRules::BusterOutcome(DealerRanks.Num())));
			if (Credit > 0 && Wallet) Wallet->CreditWin(Credit);
		}
	}
	Phase = EHavenBlackjackPhase::Resolved;
	StatusLine = Line;
	PlayerValue = Hands.Num() > 0 ? HandValue(Hands[0].Ranks) : 0;
	DealerShown = DealerValue;
	MainBet = 0;
	SideStakes.Init(0, SideIds.Num());
	Hands.Reset();
	InsuranceStake = 0;
	bInsuranceOpen = false;
	RefreshFelt();
}

void AHavenBlackjackTableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && Phase == EHavenBlackjackPhase::Betting && DealCountdown >= 0.f)
	{
		DealCountdown -= DeltaSeconds;
		if (DealCountdown <= 0.f)
		{
			DealIfReady();
		}
	}
	if (HasAuthority() && Occupant.IsValid() == false && (Phase == EHavenBlackjackPhase::Playing || Phase == EHavenBlackjackPhase::Insurance))
	{
		// Occupant left without Leave(); still finish the hand.
	}
	if (HasAuthority() && Phase == EHavenBlackjackPhase::Resolved)
	{
		// Hold the result on the felt until the next sit/click.
	}
	RefreshFelt();
}

void AHavenBlackjackTableActor::RefreshFelt()
{
	if (!TableText)
	{
		return;
	}
	int32 Chips = 0;
	if (Occupant.IsValid())
	{
		if (UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(Occupant->GetPlayerState<ASkyburnProtocolPlayerState>()))
		{
			Chips = Bag->GetChipValue();
		}
	}
	TableText->SetText(FText::FromString(FString::Printf(TEXT("%s\nYou %d   Dealer %d   Bet %d   Chips %d"),
		*StatusLine, PlayerValue, DealerShown, MainBet, Chips)));
}

FVector AHavenBlackjackTableActor::GetSeatCameraLocation() const
{
	return GetActorLocation() + GetActorForwardVector() * -90.f + FVector(0.f, 0.f, 110.f);
}

FRotator AHavenBlackjackTableActor::GetSeatCameraRotation() const
{
	return (GetActorLocation() + FVector(0.f, 0.f, 20.f) - GetSeatCameraLocation()).Rotation();
}
