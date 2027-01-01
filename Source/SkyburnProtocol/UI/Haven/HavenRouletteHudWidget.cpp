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
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

namespace
{
	bool IsRouletteRed(int32 N)
	{
		static const TSet<int32> Reds = {1,3,5,7,9,12,14,16,18,19,21,23,25,27,30,32,34,36};
		return Reds.Contains(N);
	}

	FString FormatChipShort(int32 Amount)
	{
		if (Amount >= 1000000) return FString::Printf(TEXT("%.1fM"), Amount / 1000000.f);
		if (Amount >= 1000)    return FString::Printf(TEXT("%dK"), Amount / 1000);
		return FString::FromInt(Amount);
	}
}

void UHavenRouletteHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// ~70% of 1080p screen height, generous width for crisp top-down European table!
	BuildChrome(TEXT("HAVEN ROULETTE  —  EUROPEAN TABLE"), FVector2D(1140.f, 680.f));
}

void UHavenRouletteHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshAccum += InDeltaTime;
	if (RefreshAccum >= 0.25f)
	{
		RefreshAccum = 0.f;
		RefreshFromTable();
	}
}

void UHavenRouletteHudWidget::SetupTable(AHavenRouletteTableActor* Table)
{
	TableActor = Table;
	LocalSpotBets.Reset();
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	const TArray<int32> Owned = Bag ? Bag->GetOwnedDenominations() : TArray<int32>();
	SelectedChip = Owned.Num() > 0 ? Owned[0] : 1000;
	Rebuild();
	RefreshFromTable();
}

void UHavenRouletteHudWidget::UpdateSpotChipBadge(FName SpotId)
{
	if (TObjectPtr<UTextBlock>* LabelPtr = SpotLabels.Find(SpotId))
	{
		if (UTextBlock* Label = LabelPtr->Get())
		{
			const FString Base = SpotBaseTexts.FindRef(SpotId);
			const int32 Bet = LocalSpotBets.FindRef(SpotId);
			if (Bet > 0)
			{
				Label->SetText(FText::FromString(FString::Printf(TEXT("%s\n[o %s]"), *Base, *FormatChipShort(Bet))));
				Label->SetColorAndOpacity(FSlateColor(HavenUi::Yellow()));
			}
			else
			{
				Label->SetText(FText::FromString(Base));
				Label->SetColorAndOpacity(FSlateColor(HavenUi::White()));
			}
		}
	}
}

void UHavenRouletteHudWidget::RefreshFromTable()
{
	AHavenRouletteTableActor* Table = TableActor.Get();
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS);
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);

	FString PhaseLine = TEXT("BETTING OPEN  —  20s SHARED COUNTDOWN");
	FString WinnersLine;

	if (Table)
	{
		const EHavenRoulettePhase P = Table->GetPhase();
		if (P == EHavenRoulettePhase::Spinning)
		{
			PhaseLine = TEXT("ALL BETS SET  —  WHEEL SPINNING");
		}
		else if (P == EHavenRoulettePhase::Result)
		{
			PhaseLine = TEXT("ROUND SETTLED  —  NEXT ROUND STARTING");
			WinnersLine = Table->GetWinnersBanner();
		}
		else
		{
			PhaseLine = Table->GetBoardStatus();
		}
	}

	if (PhaseBannerLabel)
	{
		PhaseBannerLabel->SetText(FText::FromString(PhaseLine));
	}

	if (WinnersBannerBox && WinnersBannerLabel)
	{
		const bool bShowWinners = !WinnersLine.IsEmpty();
		WinnersBannerBox->SetVisibility(bShowWinners ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowWinners)
		{
			WinnersBannerLabel->SetText(FText::FromString(FString::Printf(TEXT("WINNERS:  %s"), *WinnersLine)));
		}
	}

	if (BodyLabel)
	{
		const int32 Chips = Bag ? Bag->GetChipValue() : 0;
		const int32 Wagered = Wallet ? Wallet->GetDailyWagered() : 0;
		BodyLabel->SetText(FText::FromString(FString::Printf(
			TEXT("Chips: %d   |   Total Bet: %d   |   Daily Cap: %d / %d   |   Active Chip: %s"),
			Chips, CachedTotalBet, Wagered, FHavenCasinoConfig::DailyWagerCap(),
			*UHavenChipBagComponent::NameForDenom(SelectedChip))));
	}
}

void UHavenRouletteHudWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree) return;
	ContentBox->ClearChildren();
	ActionProxies.Reset();
	SpotActions.Reset();
	SpotLabels.Reset();
	SpotBaseTexts.Reset();

	auto BindSpotButton = [&](UButton* Btn, FName SpotId, const FString& BaseText)
	{
		const int32 ActionIdx = 1000 + SpotActions.Num();
		SpotActions.Add(SpotId);
		SpotBaseTexts.Add(SpotId, BaseText);
		if (UTextBlock* ChildText = Cast<UTextBlock>(Btn->GetChildAt(0)))
		{
			SpotLabels.Add(SpotId, ChildText);
		}
		UpdateSpotChipBadge(SpotId);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = ActionIdx;
		Proxy->OnClick.BindUObject(this, &UHavenRouletteHudWidget::HandleAction);
		Btn->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ActionProxies.Add(Proxy);
	};

	// 1. Phase / Countdown / "ALL BETS SET" Gold Status Banner
	UBorder* PhaseBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PhaseBox"));
	FSlateBrush PBrush;
	PBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	PBrush.TintColor = FSlateColor(FLinearColor(0.14f, 0.10f, 0.03f, 0.94f));
	PBrush.OutlineSettings.CornerRadii = FVector4(7.f, 7.f, 7.f, 7.f);
	PBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	PBrush.OutlineSettings.Width = 1.4f;
	PBrush.OutlineSettings.Color = HavenUi::GoldBorder();
	PhaseBox->SetBrush(PBrush);
	PhaseBox->SetPadding(FMargin(14.f, 8.f));
	PhaseBannerLabel = HavenUi::MakeLabel(WidgetTree, TEXT("PhaseBannerLabel"), TEXT("BETTING OPEN  —  20s"), 16, HavenUi::Yellow());
	PhaseBannerLabel->SetJustification(ETextJustify::Center);
	PhaseBox->AddChild(PhaseBannerLabel);
	if (UVerticalBoxSlot* S = ContentBox->AddChildToVerticalBox(PhaseBox)) { S->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f)); }

	// 2. WINNERS Banner
	WinnersBannerBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WinnersBannerBox"));
	FSlateBrush WBrush = PBrush;
	WBrush.TintColor = FSlateColor(FLinearColor(0.06f, 0.28f, 0.15f, 0.96f));
	WinnersBannerBox->SetBrush(WBrush);
	WinnersBannerBox->SetPadding(FMargin(12.f, 6.f));
	WinnersBannerLabel = HavenUi::MakeLabel(WidgetTree, TEXT("WinnersBannerLabel"), TEXT(""), 15, HavenUi::White());
	WinnersBannerLabel->SetJustification(ETextJustify::Center);
	WinnersBannerBox->AddChild(WinnersBannerLabel);
	WinnersBannerBox->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* S = ContentBox->AddChildToVerticalBox(WinnersBannerBox)) { S->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f)); }

	// 3. TOP-DOWN FELT TABLE CONTAINER (0 + 3x12 Grid + 2:1 Columns + Outside Bets)
	UBorder* FeltBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FeltBorder"));
	FSlateBrush FBrush;
	FBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	FBrush.TintColor = FSlateColor(HavenUi::FeltGreen());
	FBrush.OutlineSettings.CornerRadii = FVector4(10.f, 10.f, 10.f, 10.f);
	FBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	FBrush.OutlineSettings.Width = 2.0f;
	FBrush.OutlineSettings.Color = HavenUi::GoldBorder();
	FeltBorder->SetBrush(FBrush);
	FeltBorder->SetPadding(FMargin(12.f));

	UVerticalBox* FeltVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FeltVBox"));
	FeltBorder->AddChild(FeltVBox);

	// Main grid row: [ 0 ] + [ 3x12 numbers + 2:1 cols ]
	UHorizontalBox* MainGridRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("MainGridRow"));
	UButton* ZeroBtn = HavenUi::MakeColoredButton(WidgetTree, TEXT("Spot_n0"), TEXT("0"), HavenUi::SpotGreen(), HavenUi::GoldBorder(), 18);
	BindSpotButton(ZeroBtn, TEXT("n0"), TEXT("0"));
	if (UHorizontalBoxSlot* ZS = MainGridRow->AddChildToHorizontalBox(ZeroBtn))
	{
		ZS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ZS->SetPadding(FMargin(3.f));
		ZS->SetVerticalAlignment(VAlign_Fill);
	}

	UUniformGridPanel* NumGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("NumGrid"));
	NumGrid->SetSlotPadding(FMargin(2.5f));
	for (int32 Row = 0; Row < 3; ++Row)
	{
		for (int32 Col = 0; Col < 12; ++Col)
		{
			const int32 N = Col * 3 + (3 - Row);
			const FName SpotId(*FString::Printf(TEXT("n%d"), N));
			const FString NumStr = FString::FromInt(N);
			const FLinearColor Fill = IsRouletteRed(N) ? HavenUi::SpotRed() : HavenUi::SpotBlack();
			UButton* B = HavenUi::MakeColoredButton(WidgetTree, *FString::Printf(TEXT("Spot_%s"), *SpotId.ToString()), NumStr, Fill, FLinearColor(0.91f, 0.72f, 0.29f, 0.50f), 14);
			BindSpotButton(B, SpotId, NumStr);
			NumGrid->AddChildToUniformGrid(B, Row, Col);
		}
		const FName ColId(*FString::Printf(TEXT("col%d"), 3 - Row));
		UButton* CB = HavenUi::MakeColoredButton(WidgetTree, *FString::Printf(TEXT("Spot_%s"), *ColId.ToString()), TEXT("2:1"), HavenUi::SubPanelBg(), HavenUi::GoldBorder(), 13, HavenUi::Yellow());
		BindSpotButton(CB, ColId, TEXT("2:1"));
		NumGrid->AddChildToUniformGrid(CB, Row, 12);
	}
	if (UHorizontalBoxSlot* NS = MainGridRow->AddChildToHorizontalBox(NumGrid))
	{
		FSlateChildSize FillSz(ESlateSizeRule::Fill);
		FillSz.Value = 13.f;
		NS->SetSize(FillSz);
	}
	if (UVerticalBoxSlot* MS = FeltVBox->AddChildToVerticalBox(MainGridRow))
	{
		FSlateChildSize GridSz(ESlateSizeRule::Fill);
		GridSz.Value = 3.2f;
		MS->SetSize(GridSz);
	}

	// Dozens Row
	UHorizontalBox* DozRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("DozRow"));
	const TPair<const TCHAR*, FName> Dozens[] = {
		{TEXT("1st 12"), TEXT("dozen1")}, {TEXT("2nd 12"), TEXT("dozen2")}, {TEXT("3rd 12"), TEXT("dozen3")}
	};
	for (const auto& D : Dozens)
	{
		UButton* B = HavenUi::MakeColoredButton(WidgetTree, *FString::Printf(TEXT("Spot_%s"), *D.Value.ToString()), D.Key, HavenUi::SubPanelBg(), HavenUi::GoldBorder(), 14, HavenUi::Yellow());
		BindSpotButton(B, D.Value, D.Key);
		if (UHorizontalBoxSlot* S = DozRow->AddChildToHorizontalBox(B))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(3.f, 6.f, 3.f, 3.f));
		}
	}
	if (UVerticalBoxSlot* DS = FeltVBox->AddChildToVerticalBox(DozRow)) { DS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }

	// Outside Bets Row
	UHorizontalBox* OutRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("OutRow"));
	struct FOutSpec { const TCHAR* Label; FName Id; FLinearColor Col; };
	const FOutSpec Outs[] = {
		{TEXT("1 - 18"), TEXT("low"),   HavenUi::SubPanelBg()},
		{TEXT("EVEN"),   TEXT("even"),  HavenUi::SubPanelBg()},
		{TEXT("RED"),    TEXT("red"),   HavenUi::SpotRed()},
		{TEXT("BLACK"),  TEXT("black"), HavenUi::SpotBlack()},
		{TEXT("ODD"),    TEXT("odd"),   HavenUi::SubPanelBg()},
		{TEXT("19 - 36"),TEXT("high"),  HavenUi::SubPanelBg()},
	};
	for (const auto& O : Outs)
	{
		UButton* B = HavenUi::MakeColoredButton(WidgetTree, *FString::Printf(TEXT("Spot_%s"), *O.Id.ToString()), O.Label, O.Col, HavenUi::GoldBorder(), 14);
		BindSpotButton(B, O.Id, O.Label);
		if (UHorizontalBoxSlot* S = OutRow->AddChildToHorizontalBox(B))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(3.f));
		}
	}
	if (UVerticalBoxSlot* OS = FeltVBox->AddChildToVerticalBox(OutRow)) { OS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }

	if (UVerticalBoxSlot* FS = ContentBox->AddChildToVerticalBox(FeltBorder))
	{
		FS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		FS->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}

	// 4. BIGGER, CLEARER 6-COLOR CHIP SELECTOR BAR + CLEAR BETS
	UHorizontalBox* ChipBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ChipBar"));
	APlayerController* HudPC = OwnerPC.Get();
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(HudPC ? HudPC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
	const int32 AllDenoms[] = {1000, 5000, 10000, 25000, 50000, 100000};
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 Denom = AllDenoms[i];
		const int32 Count = Bag ? Bag->GetChipCount(Denom) : 0;
		const bool bSel = (Denom == SelectedChip);
		const FString Cap = bSel
			? FString::Printf(TEXT("* %s\nx%d"), *UHavenChipBagComponent::NameForDenom(Denom), Count)
			: FString::Printf(TEXT("%s\nx%d"), *UHavenChipBagComponent::NameForDenom(Denom), Count);
		UButton* CB = HavenUi::MakeColoredButton(
			WidgetTree,
			*FString::Printf(TEXT("ChipBtn_%d"), Denom),
			Cap,
			HavenUi::ChipColorForDenom(Denom),
			bSel ? HavenUi::White() : HavenUi::GoldBorder(),
			15,
			bSel ? HavenUi::Yellow() : HavenUi::White());
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = i;
		Proxy->OnClick.BindUObject(this, &UHavenRouletteHudWidget::HandleAction);
		CB->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ActionProxies.Add(Proxy);
		if (UHorizontalBoxSlot* S = ChipBar->AddChildToHorizontalBox(CB))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(4.f, 2.f));
		}
	}

	UButton* ClearBtn = HavenUi::MakeColoredButton(WidgetTree, TEXT("ClearBets"), TEXT("CLEAR\nBETS"), FLinearColor(0.42f, 0.10f, 0.12f, 0.96f), HavenUi::GoldBorder(), 14);
	UHavenClickProxy* ClearProxy = NewObject<UHavenClickProxy>(this);
	ClearProxy->Index = 100;
	ClearProxy->OnClick.BindUObject(this, &UHavenRouletteHudWidget::HandleAction);
	ClearBtn->OnClicked.AddDynamic(ClearProxy, &UHavenClickProxy::Handle);
	ActionProxies.Add(ClearProxy);
	if (UHorizontalBoxSlot* CS = ChipBar->AddChildToHorizontalBox(ClearBtn))
	{
		CS->SetPadding(FMargin(8.f, 2.f, 2.f, 2.f));
	}
	ContentBox->AddChildToVerticalBox(ChipBar);
}

void UHavenRouletteHudWidget::HandleAction(int32 Index)
{
	APlayerController* PC = OwnerPC.Get();
	if (Index >= 1000)
	{
		const int32 SIdx = Index - 1000;
		if (SpotActions.IsValidIndex(SIdx) && PC)
		{
			const FName SpotId = SpotActions[SIdx];
			if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
			{
				Haven->RequestRouletteBet(SpotId, SelectedChip);
			}
			LocalSpotBets.FindOrAdd(SpotId) += SelectedChip;
			UpdateSpotChipBadge(SpotId);
		}
		RefreshFromTable();
		return;
	}
	if (Index == 100)
	{
		if (PC)
		{
			if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
			{
				Haven->RequestRouletteClear();
			}
		}
		TArray<FName> Keys;
		LocalSpotBets.GetKeys(Keys);
		LocalSpotBets.Reset();
		for (const FName& K : Keys) { UpdateSpotChipBadge(K); }
		RefreshFromTable();
		return;
	}
	const int32 AllDenoms[] = {1000, 5000, 10000, 25000, 50000, 100000};
	if (Index >= 0 && Index < 6)
	{
		SelectedChip = AllDenoms[Index];
		Rebuild();
		RefreshFromTable();
	}
}

void UHavenRouletteHudWidget::SetTotalBet(int32 TotalBet)
{
	CachedTotalBet = TotalBet;
	if (TotalBet == 0 && LocalSpotBets.Num() > 0)
	{
		TArray<FName> Keys;
		LocalSpotBets.GetKeys(Keys);
		LocalSpotBets.Reset();
		for (const FName& K : Keys) { UpdateSpotChipBadge(K); }
	}
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(FString::Printf(TEXT("HAVEN ROULETTE  —  TOTAL BET  %d"), TotalBet)));
	}
	RefreshFromTable();
}

void UHavenRouletteHudWidget::RecordSpotBet(FName SpotId, int32 Amount)
{
	if (Amount <= 0 || SpotId.IsNone()) return;
	LocalSpotBets.FindOrAdd(SpotId) += Amount;
	UpdateSpotChipBadge(SpotId);
}

void UHavenRouletteHudWidget::ClearLocalSpotBets()
{
	TArray<FName> Keys;
	LocalSpotBets.GetKeys(Keys);
	LocalSpotBets.Empty();
	for (FName K : Keys) { UpdateSpotChipBadge(K); }
}