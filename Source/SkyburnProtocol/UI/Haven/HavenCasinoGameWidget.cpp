// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenCasinoGameWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenWalletComponent.h"
#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"

void UHavenCasinoGameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Neon Wake"), FVector2D(700.f, 620.f));
}

void UHavenCasinoGameWidget::SetupGame(ESkyburnProtocolCasinoGame Game)
{
	CurrentGame = Game;
	const TArray<int32>& Chips = FHavenCasinoConfig::BetDenominationsForGame(Game);
	SelectedBet = Chips.Num() > 0 ? Chips[0] : 1000;
	const TArray<int32>& SideChips = FHavenCasinoConfig::BlackjackSideBets().Denominations;
	SelectedSideChip = SideChips.Num() > 0 ? SideChips[0] : 1000;
	SideCircleBets.Init(0, FHavenCasinoConfig::EnabledSideBets(false).Num());
	HandsText.Reset();
	ActiveHandIndex = 0;
	bInsuranceOpen = false;
	PendingChoice = NAME_None;
	FString Title = TEXT("Blackjack");
	if (Game == ESkyburnProtocolCasinoGame::Dice) Title = TEXT("Drift dice");
	if (TitleLabel) TitleLabel->SetText(FText::FromString(Title));
	SetStatus(FText::FromString(TEXT("Pick a chip, then play. Daily wager cap resets at 00:00 UTC.")));
	Rebuild();
}

void UHavenCasinoGameWidget::SetStatus(const FText& Status)
{
	if (BodyLabel)
	{
		FString Text = Status.ToString();
		if (!HandsText.IsEmpty())
		{
			Text = HandsText + TEXT("\n") + Text;
		}
		BodyLabel->SetText(FText::FromString(Text));
	}
	RefreshWalletLine();
}

void UHavenCasinoGameWidget::ShowHands(const FString& InHandsText, int32 InActiveIndex, bool bInInsuranceOpen)
{
	HandsText = InHandsText;
	ActiveHandIndex = InActiveIndex;
	bInsuranceOpen = bInInsuranceOpen;
	Rebuild();
}

void UHavenCasinoGameWidget::RefreshWalletLine()
{
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	if (UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS))
	{
		const FString Line = FString::Printf(TEXT("Scrip %d   Today %d / %d"),
			Wallet->GetScrip(), Wallet->GetDailyWagered(), FHavenCasinoConfig::DailyWagerCap());
		if (TitleLabel)
		{
			TitleLabel->SetToolTipText(FText::FromString(Line));
		}
	}
}

void UHavenCasinoGameWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	ActionProxies.Reset();

	auto Add = [this](int32 Index, const FString& Label, bool bSelected)
	{
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Cas%d"), Index), Label, bSelected);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = Index;
		Proxy->OnClick.BindUObject(this, &UHavenCasinoGameWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ActionProxies.Add(Proxy);
		if (UVerticalBoxSlot* BoxSlot = ContentBox->AddChildToVerticalBox(Button))
		{
			BoxSlot->SetPadding(FMargin(0.f, 2.f));
		}
	};

	int32 Index = 0;
	APlayerController* ChipPC = OwnerPC.Get();
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(ChipPC ? ChipPC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
	for (const int32 Chip : FHavenCasinoConfig::BetDenominationsForGame(CurrentGame))
	{
		const int32 Count = Bag ? Bag->GetChipCount(Chip) : 0;
		Add(Index++, FString::Printf(TEXT("%s  x%d"), *UHavenChipBagComponent::NameForDenom(Chip), Count), Chip == SelectedBet);
	}

	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack)
	{
		int32 SideIndex = 200;
		for (const int32 Chip : FHavenCasinoConfig::BlackjackSideBets().Denominations)
		{
			Add(SideIndex++, FString::Printf(TEXT("Side chip %d"), Chip), Chip == SelectedSideChip);
		}
		const TArray<FHavenSideBetDef> Circles = FHavenCasinoConfig::EnabledSideBets(false);
		if (SideCircleBets.Num() != Circles.Num())
		{
			SideCircleBets.Init(0, Circles.Num());
		}
		for (int32 i = 0; i < Circles.Num(); ++i)
		{
			Add(300 + i, FString::Printf(TEXT("%s circle  %d"), *Circles[i].DisplayName, SideCircleBets[i]), SideCircleBets[i] > 0);
		}
		Add(400, TEXT("Clear side bets"), false);
		Add(100, TEXT("Deal"), true);
		Add(101, TEXT("Hit"), false);
		Add(102, TEXT("Stand"), false);
		Add(103, TEXT("Double"), false);
		Add(104, TEXT("Split"), false);
		if (bInsuranceOpen)
		{
			Add(105, TEXT("Take insurance"), true);
			Add(106, TEXT("Decline insurance"), false);
		}
	}
	else
	{
		Add(100, TEXT("Low"), PendingChoice == TEXT("low"));
		Add(101, TEXT("High"), PendingChoice == TEXT("high"));
		Add(102, TEXT("Seven"), PendingChoice == TEXT("seven"));
		Add(103, TEXT("Roll"), true);
	}
}

void UHavenCasinoGameWidget::HandleAction(int32 Index)
{
	const TArray<int32>& Chips = FHavenCasinoConfig::BetDenominationsForGame(CurrentGame);
	if (Index >= 0 && Index < Chips.Num())
	{
		SelectedBet = Chips[Index];
		Rebuild();
		SetStatus(FText::FromString(FString::Printf(TEXT("Main chip set to %d scrip."), SelectedBet)));
		return;
	}
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack && Index >= 200 && Index < 300)
	{
		const TArray<int32>& SideChips = FHavenCasinoConfig::BlackjackSideBets().Denominations;
		const int32 SideIdx = Index - 200;
		if (SideChips.IsValidIndex(SideIdx))
		{
			SelectedSideChip = SideChips[SideIdx];
			Rebuild();
			SetStatus(FText::FromString(FString::Printf(TEXT("Side chip set to %d. Place it on a circle before Deal."), SelectedSideChip)));
		}
		return;
	}
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack && Index >= 300 && Index < 400)
	{
		const int32 Circle = Index - 300;
		if (SideCircleBets.IsValidIndex(Circle))
		{
			SideCircleBets[Circle] += SelectedSideChip;
			Rebuild();
			SetStatus(FText::FromString(TEXT("Side bet placed. Wins pop and pay on the deal or dealer finish.")));
		}
		return;
	}
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack && Index == 400)
	{
		for (int32& Stake : SideCircleBets)
		{
			Stake = 0;
		}
		Rebuild();
		SetStatus(FText::FromString(TEXT("Side bets cleared.")));
		return;
	}

	APlayerController* PC = OwnerPC.Get();
	UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC);
	if (!Haven)
	{
		return;
	}

	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack)
	{
		if (Index == 100)
		{
			Haven->RequestBlackjackDeal(SelectedBet, SideCircleBets);
			return;
		}
		if (Index == 105)
		{
			Haven->RequestInsurance(SelectedSideChip);
			return;
		}
		if (Index == 106)
		{
			Haven->RequestInsurance(0);
			return;
		}
		FName Choice = TEXT("stand");
		if (Index == 101) Choice = TEXT("hit");
		else if (Index == 103) Choice = TEXT("double");
		else if (Index == 104) Choice = TEXT("split");
		Haven->RequestCasinoPlay(CurrentGame, SelectedBet, Choice);
		return;
	}

	if (CurrentGame == ESkyburnProtocolCasinoGame::Dice)
	{
		if (Index == 100) { PendingChoice = TEXT("low"); Rebuild(); return; }
		if (Index == 101) { PendingChoice = TEXT("high"); Rebuild(); return; }
		if (Index == 102) { PendingChoice = TEXT("seven"); Rebuild(); return; }
		if (PendingChoice.IsNone())
		{
			SetStatus(FText::FromString(TEXT("Pick low, high, or seven first.")));
			return;
		}
		Haven->RequestCasinoPlay(CurrentGame, SelectedBet, PendingChoice);
	}
}
