// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenExchangeWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenChipBagComponent.h"
#include "Haven/HavenPlayerComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UHavenExchangeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Exchange"), FVector2D(980.f, 620.f));
	if (RootCanvas && WidgetTree)
	{
		UButton* Chips = HavenUi::MakeButton(WidgetTree, TEXT("TabChips"), TEXT("CHIPS"), true);
		Chips->OnClicked.AddDynamic(this, &UHavenExchangeWidget::TabChips);
		UButton* Money = HavenUi::MakeButton(WidgetTree, TEXT("TabMoney"), TEXT("MONEY"));
		Money->OnClicked.AddDynamic(this, &UHavenExchangeWidget::TabMoney);
		UButton* Confirm = HavenUi::MakeButton(WidgetTree, TEXT("ConfirmEx"), TEXT("Confirm"), true);
		Confirm->OnClicked.AddDynamic(this, &UHavenExchangeWidget::ConfirmClicked);
		BagLabel = HavenUi::MakeLabel(WidgetTree, TEXT("BagLabel"), TEXT("BAG"), 14, HavenUi::White());
		ScripLabel = HavenUi::MakeLabel(WidgetTree, TEXT("ScripLabel"), TEXT("Scrip 0"), 14, HavenUi::Yellow());
		HavenUi::Place(RootCanvas, Chips, FVector2D(-280.f, -230.f), FVector2D(140.f, 32.f));
		HavenUi::Place(RootCanvas, Money, FVector2D(-120.f, -230.f), FVector2D(140.f, 32.f));
		HavenUi::Place(RootCanvas, Confirm, FVector2D(-200.f, 230.f), FVector2D(160.f, 32.f));
		HavenUi::Place(RootCanvas, BagLabel, FVector2D(240.f, 0.f), FVector2D(280.f, 280.f));
		HavenUi::Place(RootCanvas, ScripLabel, FVector2D(-300.f, 250.f), FVector2D(220.f, 24.f));
	}
}

void UHavenExchangeWidget::RefreshFromPlayer()
{
	APlayerController* PC = OwnerPC.Get();
	ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	if (ScripLabel && PS)
	{
		ScripLabel->SetText(FText::FromString(FString::Printf(TEXT("Scrip %d"), PS->GetCurrency())));
	}
	if (BagLabel && Bag)
	{
		FString Text = FString::Printf(TEXT("BAG  %d / %d\n"), Bag->GetUsedSlots(), Bag->GetMaxSlots());
		for (const FHavenChipStack& Stack : Bag->GetStacks())
		{
			if (Stack.Count > 0)
			{
				Text += FString::Printf(TEXT("%s  x%d\n"), *UHavenChipBagComponent::NameForDenom(Stack.Denomination), Stack.Count);
			}
		}
		Text += FString::Printf(TEXT("Chip value %d"), Bag->GetChipValue());
		BagLabel->SetText(FText::FromString(Text));
	}
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(bMoneyTab
			? TEXT("MONEY  Cash chips back to scrip at 1:1.")
			: TEXT("CHIPS  Buy chips with scrip at 1:1.")));
	}
	Rebuild();
}

void UHavenExchangeWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	ActionProxies.Reset();
	const int32 Denoms[] = { 1000, 5000, 10000, 25000, 50000, 100000 };
	for (int32 i = 0; i < 6; ++i)
	{
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Ex%d"), Denoms[i]),
			FString::Printf(TEXT("%s  %s"), *UHavenChipBagComponent::NameForDenom(Denoms[i]), bMoneyTab ? TEXT("cash") : TEXT("buy")),
			Denoms[i] == SelectedDenom);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = Denoms[i];
		Proxy->OnClick.BindUObject(this, &UHavenExchangeWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ActionProxies.Add(Proxy);
		ContentBox->AddChildToVerticalBox(Button);
	}
}

void UHavenExchangeWidget::HandleAction(int32 Index)
{
	SelectedDenom = Index;
	Rebuild();
}

void UHavenExchangeWidget::TabChips()
{
	bMoneyTab = false;
	RefreshFromPlayer();
}

void UHavenExchangeWidget::TabMoney()
{
	bMoneyTab = true;
	RefreshFromPlayer();
}

void UHavenExchangeWidget::ConfirmClicked()
{
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->RequestExchange(bMoneyTab, SelectedDenom, SelectedCount);
	}
}
