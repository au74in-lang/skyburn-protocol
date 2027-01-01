// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenCasinoGameWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenWalletComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"

void UHavenCasinoGameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Neon Wake"), FVector2D(620.f, 500.f));
}

void UHavenCasinoGameWidget::SetupGame(ESkyburnProtocolCasinoGame Game)
{
	CurrentGame = Game;
	const TArray<int32>& Chips = FHavenCasinoConfig::BetDenominationsForGame(Game);
	SelectedBet = Chips.Num() > 0 ? Chips[0] : 1000;
	PendingChoice = NAME_None;
	FString Title = TEXT("Slots");
	if (Game == ESkyburnProtocolCasinoGame::Blackjack) Title = TEXT("Blackjack");
	if (Game == ESkyburnProtocolCasinoGame::Dice) Title = TEXT("Drift dice");
	if (TitleLabel) TitleLabel->SetText(FText::FromString(Title));
	SetStatus(FText::FromString(TEXT("Pick a chip, then play. Daily wager cap resets at 00:00 UTC.")));
	Rebuild();
}

void UHavenCasinoGameWidget::SetStatus(const FText& Status)
{
	if (BodyLabel)
	{
		BodyLabel->SetText(Status);
	}
	RefreshWalletLine();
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
		if (UVerticalBoxSlot* Slot = ContentBox->AddChildToVerticalBox(Button))
		{
			Slot->SetPadding(FMargin(0.f, 3.f));
		}
	};

	int32 Index = 0;
	for (const int32 Chip : FHavenCasinoConfig::BetDenominationsForGame(CurrentGame))
	{
		Add(Index++, FString::Printf(TEXT("Chip %d"), Chip), Chip == SelectedBet);
	}

	if (CurrentGame == ESkyburnProtocolCasinoGame::Slots)
	{
		Add(100, TEXT("Spin"), true);
	}
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack)
	{
		Add(100, TEXT("Deal"), true);
		Add(101, TEXT("Hit"), false);
		Add(102, TEXT("Stand"), false);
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
		SetStatus(FText::FromString(FString::Printf(TEXT("Chip set to %d scrip."), SelectedBet)));
		return;
	}

	APlayerController* PC = OwnerPC.Get();
	UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC);
	if (!Haven)
	{
		return;
	}

	FName Choice = TEXT("spin");
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack)
	{
		if (Index == 100) Choice = TEXT("deal");
		else if (Index == 101) Choice = TEXT("hit");
		else Choice = TEXT("stand");
	}
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Dice)
	{
		if (Index == 100) { PendingChoice = TEXT("low"); Rebuild(); return; }
		if (Index == 101) { PendingChoice = TEXT("high"); Rebuild(); return; }
		if (Index == 102) { PendingChoice = TEXT("seven"); Rebuild(); return; }
		if (PendingChoice.IsNone())
		{
			SetStatus(FText::FromString(TEXT("Pick low, high, or seven first.")));
			return;
		}
		Choice = PendingChoice;
	}

	Haven->RequestCasinoPlay(CurrentGame, SelectedBet, Choice);
}
