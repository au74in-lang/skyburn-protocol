// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenSlotsWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UHavenSlotsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Slots"), FVector2D(640.f, 520.f));
	if (RootCanvas && WidgetTree)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			UTextBlock* Cell = HavenUi::MakeLabel(WidgetTree, *FString::Printf(TEXT("Reel%d"), i), TEXT("-"), 16, HavenUi::White());
			Cell->SetJustification(ETextJustify::Center);
			ReelLabels.Add(Cell);
			const int32 Col = i % 3;
			const int32 Row = i / 3;
			HavenUi::Place(RootCanvas, Cell, FVector2D(-120.f + Col * 120.f, -70.f + Row * 36.f), FVector2D(100.f, 28.f));
		}
		PaylineLabel = HavenUi::MakeLabel(WidgetTree, TEXT("Payline"), TEXT("Payline: center row"), 13, HavenUi::Yellow());
		HavenUi::Place(RootCanvas, PaylineLabel, FVector2D(0.f, 50.f), FVector2D(280.f, 22.f));
		UButton* Spin = HavenUi::MakeButton(WidgetTree, TEXT("SpinBtn"), TEXT("Spin"), true);
		Spin->OnClicked.AddDynamic(this, &UHavenSlotsWidget::SpinClicked);
		HavenUi::Place(RootCanvas, Spin, FVector2D(0.f, 210.f), FVector2D(160.f, 34.f));
	}
}

void UHavenSlotsWidget::SetupMachine()
{
	const TArray<int32>& Chips = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots);
	SelectedBet = Chips.Num() > 0 ? Chips[0] : 1000;
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(TEXT("Slots")));
	}
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(TEXT("Pick a bet, then pull Spin. Center payline pays automatically.")));
	}
	RefreshReels(0, 1, 2);
	RebuildBets();
}

FString UHavenSlotsWidget::SymbolName(int32 Symbol) const
{
	switch (Symbol)
	{
	case 0: return TEXT("DRIFT");
	case 1: return TEXT("WAKE");
	case 2: return TEXT("HULL");
	case 3: return TEXT("RELIC");
	default: return TEXT("NEON");
	}
}

void UHavenSlotsWidget::RefreshReels(int32 ReelA, int32 ReelB, int32 ReelC)
{
	const int32 Center[3] = { ReelA, ReelB, ReelC };
	for (int32 i = 0; i < ReelLabels.Num(); ++i)
	{
		const int32 Col = i % 3;
		const int32 Row = i / 3;
		const int32 Symbol = (Center[Col] + Row + 4) % 5;
		if (ReelLabels[i])
		{
			ReelLabels[i]->SetText(FText::FromString(SymbolName(Row == 1 ? Center[Col] : Symbol)));
			ReelLabels[i]->SetColorAndOpacity(FSlateColor(Row == 1 ? HavenUi::Yellow() : HavenUi::Muted()));
		}
	}
}

void UHavenSlotsWidget::RebuildBets()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	BetProxies.Reset();
	int32 Index = 0;
	APlayerController* ChipPC = OwnerPC.Get();
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(ChipPC ? ChipPC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
	for (const int32 Chip : FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots))
	{
		const int32 Count = Bag ? Bag->GetChipCount(Chip) : 0;
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("SlotBet%d"), Chip), FString::Printf(TEXT("%s  x%d"), *UHavenChipBagComponent::NameForDenom(Chip), Count), Chip == SelectedBet);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = Index++;
		Proxy->OnClick.BindUObject(this, &UHavenSlotsWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		BetProxies.Add(Proxy);
		if (UVerticalBoxSlot* BoxSlot = ContentBox->AddChildToVerticalBox(Button))
		{
			BoxSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
}

void UHavenSlotsWidget::HandleAction(int32 Index)
{
	const TArray<int32>& Chips = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots);
	if (Chips.IsValidIndex(Index))
	{
		SelectedBet = Chips[Index];
		RebuildBets();
		if (BodyLabel)
		{
			BodyLabel->SetText(FText::FromString(FString::Printf(TEXT("Bet set to %d scrip. Pull Spin."), SelectedBet)));
		}
	}
}

void UHavenSlotsWidget::SpinClicked()
{
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->RequestCasinoPlay(ESkyburnProtocolCasinoGame::Slots, SelectedBet, TEXT("spin"));
	}
}

void UHavenSlotsWidget::SetMachineStatus(const FString& Message)
{
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(Message));
	}
}

void UHavenSlotsWidget::ShowResult(int32 ReelA, int32 ReelB, int32 ReelC, int32 Paid, const FString& Message)
{
	RefreshReels(ReelA, ReelB, ReelC);
	if (PaylineLabel)
	{
		PaylineLabel->SetText(FText::FromString(FString::Printf(TEXT("Payline  %s  %s  %s"), *SymbolName(ReelA), *SymbolName(ReelB), *SymbolName(ReelC))));
	}
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(Message.IsEmpty()
			? FString::Printf(TEXT("Paid %d in chips."), Paid)
			: Message));
	}
}
