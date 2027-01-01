// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "Haven/HavenTypes.h"
#include "HavenCosmeticsStoreWidget.generated.h"

class UHavenClickProxy;

UCLASS()
class SKYBURNPROTOCOL_API UHavenCosmeticsStoreWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshCatalog();

protected:
	void Rebuild();
	void HandleAction(int32 Index);
	void BuildOffers();

	UFUNCTION() void PreviewClicked();
	UFUNCTION() void BuyClicked();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ItemProxies;
	TArray<FHavenCosmeticOffer> Offers;
	int32 SelectedIndex = 0;
};
