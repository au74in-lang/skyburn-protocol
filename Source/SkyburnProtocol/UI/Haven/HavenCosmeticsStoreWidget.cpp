// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenCosmeticsStoreWidget.h"
#include "UI/Haven/HavenClickProxy.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"

static FHavenCosmeticOffer MakeOffer(const TCHAR* Id, const TCHAR* Name, const TCHAR* Category, const TCHAR* Price, const TCHAR* Blurb, bool bFree)
{
	FHavenCosmeticOffer Offer;
	Offer.CosmeticId = FName(Id);
	Offer.DisplayName = Name;
	Offer.Category = Category;
	Offer.PriceLabel = Price;
	Offer.PreviewBlurb = Blurb;
	Offer.bFree = bFree;
	return Offer;
}

void UHavenCosmeticsStoreWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Cosmetics"), FVector2D(640.f, 520.f));
	if (RootCanvas && WidgetTree)
	{
		UButton* Preview = HavenUi::MakeButton(WidgetTree, TEXT("PreviewBtn"), TEXT("Preview"), true);
		Preview->OnClicked.AddDynamic(this, &UHavenCosmeticsStoreWidget::PreviewClicked);
		UButton* Buy = HavenUi::MakeButton(WidgetTree, TEXT("BuyBtn"), TEXT("Buy"));
		Buy->OnClicked.AddDynamic(this, &UHavenCosmeticsStoreWidget::BuyClicked);
		HavenUi::Place(RootCanvas, Preview, FVector2D(-90.f, 210.f), FVector2D(140.f, 32.f));
		HavenUi::Place(RootCanvas, Buy, FVector2D(90.f, 210.f), FVector2D(140.f, 32.f));
	}
	BuildOffers();
	RefreshCatalog();
}

void UHavenCosmeticsStoreWidget::BuildOffers()
{
	Offers.Reset();
	Offers.Add(MakeOffer(TEXT("suit-a"), TEXT("Suit A"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual suit only. Same height and hitboxes."), false));
	Offers.Add(MakeOffer(TEXT("suit-b"), TEXT("Suit B"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual suit only. Same height and hitboxes."), false));
	Offers.Add(MakeOffer(TEXT("suit-c"), TEXT("Suit C"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual suit only. Same height and hitboxes."), false));
	Offers.Add(MakeOffer(TEXT("suit-d"), TEXT("Suit D"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual suit only. Same height and hitboxes."), false));
	Offers.Add(MakeOffer(TEXT("helmet-dusk"), TEXT("Dusk helmet"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual helmet. Does not change the head hitbox."), false));
	Offers.Add(MakeOffer(TEXT("scarf"), TEXT("Scarf"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual scarf. Cosmetic only."), false));
	Offers.Add(MakeOffer(TEXT("visor"), TEXT("Visor"), TEXT("Outfit"), TEXT("$4.99"), TEXT("Visual visor. Does not change the head hitbox."), false));
	Offers.Add(MakeOffer(TEXT("skin-ion"), TEXT("Ion paint"), TEXT("Ship paint"), TEXT("Free"), TEXT("Default Loan Skiff paint. Handling stays the same."), true));
	Offers.Add(MakeOffer(TEXT("skin-ember"), TEXT("Ember paint"), TEXT("Ship paint"), TEXT("$4.99"), TEXT("Ship paint only. Speed, cargo, and combat stay the same."), false));
	Offers.Add(MakeOffer(TEXT("skin-bloom"), TEXT("Bloom paint"), TEXT("Ship paint"), TEXT("$4.99"), TEXT("Ship paint only. Speed, cargo, and combat stay the same."), false));
	Offers.Add(MakeOffer(TEXT("skin-moss"), TEXT("Moss paint"), TEXT("Ship paint"), TEXT("$4.99"), TEXT("Ship paint only. Speed, cargo, and combat stay the same."), false));
	Offers.Add(MakeOffer(TEXT("skin-frost"), TEXT("Frost paint"), TEXT("Ship paint"), TEXT("$4.99"), TEXT("Ship paint only. Speed, cargo, and combat stay the same."), false));
	Offers.Add(MakeOffer(TEXT("skin-nightwake"), TEXT("Nightwake paint"), TEXT("Ship paint"), TEXT("$4.99"), TEXT("Ship paint only. Speed, cargo, and combat stay the same."), false));
	Offers.Add(MakeOffer(TEXT("decal-stripe"), TEXT("Hull ID stripe"), TEXT("Decal"), TEXT("$4.99"), TEXT("Visual hull stripe. Cosmetic only."), false));
	Offers.Add(MakeOffer(TEXT("decal-stencil"), TEXT("Hangar stencil"), TEXT("Decal"), TEXT("$4.99"), TEXT("Visual hangar stencil. Cosmetic only."), false));
	Offers.Add(MakeOffer(TEXT("decal-wear"), TEXT("Frontier wear"), TEXT("Decal"), TEXT("$4.99"), TEXT("Visual wear overlay. Cosmetic only."), false));
}

void UHavenCosmeticsStoreWidget::RefreshCatalog()
{
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(TEXT("Real-money placeholder prices. Cosmetic only. Buy never charges.")));
	}
	Rebuild();
}

void UHavenCosmeticsStoreWidget::Rebuild()
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}
	ContentBox->ClearChildren();
	ItemProxies.Reset();
	for (int32 i = 0; i < Offers.Num(); ++i)
	{
		const FHavenCosmeticOffer& Offer = Offers[i];
		const FString Label = FString::Printf(TEXT("%s  ·  %s  ·  %s"), *Offer.Category, *Offer.DisplayName, *Offer.PriceLabel);
		UButton* Button = HavenUi::MakeButton(WidgetTree, *FString::Printf(TEXT("Cos%d"), i), Label, i == SelectedIndex);
		UHavenClickProxy* Proxy = NewObject<UHavenClickProxy>(this);
		Proxy->Index = i;
		Proxy->OnClick.BindUObject(this, &UHavenCosmeticsStoreWidget::HandleAction);
		Button->OnClicked.AddDynamic(Proxy, &UHavenClickProxy::Handle);
		ItemProxies.Add(Proxy);
		if (UVerticalBoxSlot* BoxSlot = ContentBox->AddChildToVerticalBox(Button))
		{
			BoxSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
}

void UHavenCosmeticsStoreWidget::HandleAction(int32 Index)
{
	if (Offers.IsValidIndex(Index))
	{
		SelectedIndex = Index;
		Rebuild();
		PreviewClicked();
	}
}

void UHavenCosmeticsStoreWidget::PreviewClicked()
{
	if (!Offers.IsValidIndex(SelectedIndex) || !BodyLabel)
	{
		return;
	}
	const FHavenCosmeticOffer& Offer = Offers[SelectedIndex];
	BodyLabel->SetText(FText::FromString(FString::Printf(TEXT("Preview: %s\n%s\n%s"), *Offer.DisplayName, *Offer.PreviewBlurb, *Offer.PriceLabel)));
}

void UHavenCosmeticsStoreWidget::BuyClicked()
{
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(TEXT("Store coming soon")));
	}
}
