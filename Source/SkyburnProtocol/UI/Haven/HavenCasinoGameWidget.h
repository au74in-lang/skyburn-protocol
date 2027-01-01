// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenCasinoGameWidget.generated.h"

class UHavenClickProxy;

UCLASS()
class SKYBURNPROTOCOL_API UHavenCasinoGameWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupGame(ESkyburnProtocolCasinoGame Game);
	void SetStatus(const FText& Status);
	void ShowHands(const FString& HandsText, int32 ActiveIndex, bool bInsuranceOpen);

protected:
	void Rebuild();
	void HandleAction(int32 Index);
	void RefreshWalletLine();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ActionProxies;
	ESkyburnProtocolCasinoGame CurrentGame = ESkyburnProtocolCasinoGame::Blackjack;
	int32 SelectedBet = 1000;
	int32 SelectedSideChip = 1000;
	TArray<int32> SideCircleBets;
	FString HandsText;
	int32 ActiveHandIndex = 0;
	bool bInsuranceOpen = false;
	FName PendingChoice = NAME_None;
};
