// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenRouletteHudWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenRouletteTableActor.h"
#include "Haven/HavenWalletComponent.h"
#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"

void UHavenRouletteHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Roulette"), FVector2D(360.f, 460.f));
}

void UHavenRouletteHudWidget::SetupTable(AHavenRouletteTableActor* Table)
{
	TableActor = Table;
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	const TArray<int32> Owned = Bag ? Bag->GetOwnedDenominations() : TArray<int32>();
	SelectedChip = Owned.Num() > 0 ? Owned[0] : 1000;
	RefreshFromTable();
	Rebuild();
}

void UHavenRouletteHudWidget::RefreshFromTable()
{
	AHavenRouletteTableActor* Table = TableActor.Get();
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS);
	FString Line = TEXT("Click a number or outside bet. Esc leaves the table.");
	if (Table)
	{
		Line = Table->GetBoardStatus();
	}
	if (Wallet)
	{
		UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
		Line += FString::Printf(TEXT("\nChips %d   Today %d / %d"), Bag ? Bag->GetChipValue() : 0, Wallet->GetDailyWagered(), FHavenCasinoConfig::DailyWagerCap());
	}
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(Line));
	}
}

void UHavenRouletteHudWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	ActionProxies.Reset();
	int32 Index = 0;
	APlayerController* HudPC = OwnerPC.Get();
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(HudPC ? HudPC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
	const TArray<int32> Owned = Bag ? Bag->GetOwnedDenominations() : TArray<int32>();
	for (const int32 Chip : Owned)
	{
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Chip%d"), Chip), FString::Printf(TEXT("%s  x%d"), *UHavenChipBagComponent::NameForDenom(Chip), Bag->GetChipCount(Chip)), Chip == SelectedChip);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = Index++;
		Proxy->OnClick.BindUObject(this, &UHavenRouletteHudWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ActionProxies.Add(Proxy);
		if (UVerticalBoxSlot* BoxSlot = ContentBox->AddChildToVerticalBox(Button))
		{
			BoxSlot->SetPadding(FMargin(0.f, 3.f));
		}
	}

	UButton* Clear = HavenUi::MakeButton(WidgetTree, TEXT("ClearBets"), TEXT("Clear bets"));
	UHavenClickProxy* ClearProxy = NewObject<UHavenClickProxy>(this);
	ClearProxy->Index = 100;
	ClearProxy->OnClick.BindUObject(this, &UHavenRouletteHudWidget::HandleAction);
	Clear->OnClicked.AddDynamic(ClearProxy, &UHavenClickProxy::Handle);
	ActionProxies.Add(ClearProxy);
	ContentBox->AddChildToVerticalBox(Clear);
}

void UHavenRouletteHudWidget::HandleAction(int32 Index)
{
	if (Index == 100)
	{
		if (APlayerController* PC = OwnerPC.Get())
		{
			if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
			{
				Haven->RequestRouletteClear();
			}
		}
		return;
	}
	APlayerController* PC = OwnerPC.Get();
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
	const TArray<int32> Owned = Bag ? Bag->GetOwnedDenominations() : TArray<int32>();
	if (Owned.IsValidIndex(Index))
	{
		SelectedChip = Owned[Index];
		Rebuild();
	}
}

void UHavenRouletteHudWidget::SetTotalBet(int32 TotalBet)
{
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(FString::Printf(TEXT("Total Bet  %d"), TotalBet)));
	}
}
