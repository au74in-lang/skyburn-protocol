// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenMarketBrowseWidget.h"
#include "UI/Haven/HavenUiStyle.h"
#include "Haven/HavenPlayerComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/PlayerController.h"

void UHavenMarketBrowseWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildChrome(TEXT("Plaza Market"), FVector2D(520.f, 320.f));
	if (RootCanvas && WidgetTree)
	{
		UButton* Open = HavenUi::MakeButton(WidgetTree, TEXT("OpenStore"), TEXT("Open cosmetics store"), true);
		Open->OnClicked.AddDynamic(this, &UHavenMarketBrowseWidget::OpenStore);
		HavenUi::Place(RootCanvas, Open, FVector2D(0.f, 80.f), FVector2D(240.f, 34.f));
	}
}

void UHavenMarketBrowseWidget::SetupStall(const FString& StallName)
{
	if (TitleLabel)
	{
		TitleLabel->SetText(FText::FromString(StallName));
	}
	if (BodyLabel)
	{
		BodyLabel->SetText(FText::FromString(TEXT("Cosmetic stall only. No loot trading and no selling. Browse pieces here, then open the cosmetics storefront.")));
	}
}

void UHavenMarketBrowseWidget::OpenStore()
{
	if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(OwnerPC.Get()))
	{
		Haven->OpenCosmeticsStore();
	}
}
