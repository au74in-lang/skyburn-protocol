// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Haven/HavenTypes.h"
#include "HavenPlayerComponent.generated.h"

class APlayerController;
class AHavenStationActor;
class AHavenRouletteTableActor;
class AHavenSeatActor;
class UHavenPanelWidget;
class UHavenDialogueWidget;
class UHavenCasinoGameWidget;
class UHavenRouletteHudWidget;
class UHavenCosmeticsStoreWidget;
class UHavenQuestTerminalWidget;
class UHavenQuestTrackerWidget;
class UHavenMarketBrowseWidget;

UCLASS(ClassGroup = (Haven), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UHavenPlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHavenPlayerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	static UHavenPlayerComponent* FindOrAdd(APlayerController* PC);

	void OpenStation(AHavenStationActor* Station);
	void OpenCasinoGame(ESkyburnProtocolCasinoGame Game);
	void OpenCosmeticsStore();
	void OpenQuestTerminal();
	void OpenMarketStall(const FString& StallName);
	void BeginRoulettePlay(AHavenRouletteTableActor* Table);
	void CloseOpenUi();

	bool IsBlockingUi() const;
	bool TryHandleEscape();

	void RequestCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice);
	void RequestRouletteBet(FName SpotId, int32 Amount);
	void RequestRouletteClear();
	void RequestQuestAction(FName Action, FName QuestId);
	void SetSeated(AHavenSeatActor* Seat, bool bSit);

	UFUNCTION(Client, Reliable)
	void ClientOpenStation(AHavenStationActor* Station);

	UFUNCTION(Client, Reliable)
	void ClientCasinoStatus(const FString& Status);

	UFUNCTION(Client, Reliable)
	void ClientQuestStatus(const FString& Status);

	UFUNCTION(Server, Reliable)
	void ServerCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice);

	UFUNCTION(Server, Reliable)
	void ServerRouletteBet(AHavenRouletteTableActor* Table, FName SpotId, int32 Amount);

	UFUNCTION(Server, Reliable)
	void ServerRouletteClear(AHavenRouletteTableActor* Table);

	UFUNCTION(Server, Reliable)
	void ServerQuestAction(FName Action, FName QuestId);

	UFUNCTION(Server, Reliable)
	void ServerSetSeated(AHavenSeatActor* Seat, bool bSit);

protected:
	void EnsureWidgets();
	void ShowPanel(UHavenPanelWidget* Panel, EHavenPanelKind Kind);
	void HideAllPanels();
	void ApplyCursor(bool bVisible);
	void TickRouletteClick();
	APlayerController* GetPC() const;

	UPROPERTY() TObjectPtr<UHavenDialogueWidget> DialogueWidget;
	UPROPERTY() TObjectPtr<UHavenCasinoGameWidget> CasinoWidget;
	UPROPERTY() TObjectPtr<UHavenRouletteHudWidget> RouletteHud;
	UPROPERTY() TObjectPtr<UHavenCosmeticsStoreWidget> CosmeticsWidget;
	UPROPERTY() TObjectPtr<UHavenQuestTerminalWidget> QuestWidget;
	UPROPERTY() TObjectPtr<UHavenQuestTrackerWidget> TrackerWidget;
	UPROPERTY() TObjectPtr<UHavenMarketBrowseWidget> MarketWidget;

	EHavenPanelKind OpenKind = EHavenPanelKind::None;
	TWeakObjectPtr<AHavenRouletteTableActor> ActiveRoulette;
	TWeakObjectPtr<AHavenSeatActor> ActiveSeat;
	bool bRouletteMouseDown = false;

	TArray<int32> BlackjackPlayer;
	TArray<int32> BlackjackDealer;
	int32 BlackjackBet = 0;
	bool bBlackjackLive = false;
};
