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
class UHavenSlotsWidget;
class UHavenRouletteHudWidget;
class UHavenCosmeticsStoreWidget;
class UHavenQuestTerminalWidget;
class UHavenQuestTrackerWidget;
class UHavenMarketBrowseWidget;
class UHavenExchangeWidget;
class UHavenResultBannerWidget;
class ACameraActor;
class AHavenStationActor;

struct FHavenBJHand
{
	TArray<int32> Ranks;
	TArray<int32> Suits;
	int32 Bet = 0;
	bool bFromSplit = false;
	bool bDoubled = false;
	bool bDone = false;
};

UCLASS(ClassGroup = (Haven), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UHavenPlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHavenPlayerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static UHavenPlayerComponent* FindOrAdd(APlayerController* PC);

	UFUNCTION(BlueprintCallable)
	void OpenStation(AHavenStationActor* Station);
	UFUNCTION(BlueprintCallable)
	void OpenCasinoGame(ESkyburnProtocolCasinoGame Game);
	UFUNCTION(BlueprintCallable)
	void OpenSlotsMachine();
	UFUNCTION(BlueprintCallable)
	void OpenCosmeticsStore();
	UFUNCTION(BlueprintCallable)
	void OpenQuestTerminal();
	void OpenMarketStall(const FString& StallName);
	UFUNCTION(BlueprintCallable)
	void BeginRoulettePlay(AHavenRouletteTableActor* Table);
	void EngageCasino(AHavenStationActor* Station);
	bool IsEngagedWith(const AHavenStationActor* Station) const;
	bool IsCasinoSeated() const { return bCasinoSeated; }
	int32 GetSelectedChip() const { return SelectedChip; }
	UFUNCTION(BlueprintCallable)
	void CloseOpenUi();

	bool IsBlockingUi() const;
	bool TryHandleEscape();

	UFUNCTION(BlueprintCallable)
	void RequestCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice);
	UFUNCTION(BlueprintCallable)
	void RequestBlackjackDeal(int32 MainBet, const TArray<int32>& SideStakes);
	void RequestInsurance(int32 Amount);
	UFUNCTION(BlueprintCallable)
	void RequestRouletteBet(FName SpotId, int32 Amount);
	void RequestRouletteClear();
	void RequestRouletteRemove(FName SpotId, int32 Amount);
	UFUNCTION(BlueprintCallable)
	void RequestExchange(bool bCashOut, int32 Denomination, int32 Count);
	UFUNCTION(BlueprintCallable)
	void OpenExchange();
	void RequestQuestAction(FName Action, FName QuestId);
	void SetSeated(AHavenSeatActor* Seat, bool bSit);

	UFUNCTION(Client, Reliable)
	void ClientOpenStation(AHavenStationActor* Station);

	UFUNCTION(Client, Reliable)
	void ClientCasinoStatus(const FString& Status);

	UFUNCTION(Client, Reliable)
	void ClientBlackjackView(const FString& HandsText, int32 ActiveIndex, bool bInInsuranceOpen);

	UFUNCTION(Client, Reliable)
	void ClientSlotsResult(int32 ReelA, int32 ReelB, int32 ReelC, int32 Paid, const FString& Message);

	UFUNCTION(Client, Reliable)
	void ClientQuestStatus(const FString& Status);

	UFUNCTION(Server, Reliable)
	void ServerCasinoPlay(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice);

	UFUNCTION(Server, Reliable)
	void ServerBlackjackDeal(int32 MainBet, const TArray<int32>& SideStakes);

	UFUNCTION(Server, Reliable)
	void ServerInsurance(int32 Amount);

	UFUNCTION(Server, Reliable)
	void ServerRouletteBet(AHavenRouletteTableActor* Table, FName SpotId, int32 Amount);

	UFUNCTION(Server, Reliable)
	void ServerRouletteClear(AHavenRouletteTableActor* Table);

	UFUNCTION(Server, Reliable)
	void ServerRouletteRemove(AHavenRouletteTableActor* Table, FName SpotId, int32 Amount);

	UFUNCTION(Server, Reliable)
	void ServerExchange(bool bCashOut, int32 Denomination, int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerQuestAction(FName Action, FName QuestId);

	UFUNCTION(Server, Reliable)
	void ServerSetSeated(AHavenSeatActor* Seat, bool bSit);

	UFUNCTION(Server, Reliable)
	void ServerCasinoWorldClick(AHavenStationActor* Station, FName HitId, int32 Chip, bool bRemove);

	UFUNCTION(Server, Reliable)
	void ServerLeaveCasino(AHavenStationActor* Station);

protected:
	void EnsureWidgets();
	void ShowPanel(UHavenPanelWidget* Panel, EHavenPanelKind Kind);
	void HideAllPanels();
	void ApplyCursor(bool bVisible);
	void TickRouletteClick();
	APlayerController* GetPC() const;

	UPROPERTY() TObjectPtr<UHavenDialogueWidget> DialogueWidget;
	UPROPERTY() TObjectPtr<UHavenCasinoGameWidget> CasinoWidget;
	UPROPERTY() TObjectPtr<UHavenSlotsWidget> SlotsWidget;
	UPROPERTY() TObjectPtr<UHavenRouletteHudWidget> RouletteHud;
	UPROPERTY() TObjectPtr<UHavenCosmeticsStoreWidget> CosmeticsWidget;
	UPROPERTY() TObjectPtr<UHavenQuestTerminalWidget> QuestWidget;
	UPROPERTY() TObjectPtr<UHavenQuestTrackerWidget> TrackerWidget;
	UPROPERTY() TObjectPtr<UHavenMarketBrowseWidget> MarketWidget;
	UPROPERTY() TObjectPtr<UHavenExchangeWidget> ExchangeWidget;
	UPROPERTY() TObjectPtr<UHavenResultBannerWidget> ResultBanner;

	EHavenPanelKind OpenKind = EHavenPanelKind::None;
	TWeakObjectPtr<AHavenRouletteTableActor> ActiveRoulette;
	TWeakObjectPtr<AHavenStationActor> ActiveCasino;
	int32 SelectedChip = 1000;
	bool bDevBlackjackChipsGranted = false;
	void GrantDevBlackjackChips();
	bool bCasinoMouseDown = false;
	bool bCasinoRightDown = false;
	FTransform SavedCasinoPawn;
	bool bCasinoSeated = false;
	bool bCasinoExitKeyDown = false;
	float CasinoExitHoldTime = 0.f;
	bool bCasinoExitArmed = false;
	UPROPERTY()
	TObjectPtr<APawn> HiddenCasinoPawn;
	TWeakObjectPtr<AHavenSeatActor> ActiveSeat;
	bool bRouletteMouseDown = false;
	bool bRouletteRightDown = false;
	bool bExchangeKeyDown = false;
	TWeakObjectPtr<ACameraActor> RouletteCamera;
	void EnterRouletteCamera(AHavenRouletteTableActor* Table);
	void LeaveRouletteCamera();
	void TickExchangeKey();
	void TickCasinoClick();
	void EnterCasinoSeat(AHavenStationActor* Station);
	void LeaveCasinoSeat();
	void WalkAwayFromCasino();
	void TickRouletteHover();
	AHavenStationActor* FindNearbyCasinoStation() const;

	TArray<int32> BlackjackPlayer;
	TArray<int32> BlackjackDealer;
	TArray<int32> BlackjackPlayerSuits;
	TArray<int32> BlackjackDealerSuits;
	TArray<FHavenBJHand> BlackjackHands;
	int32 ActiveHandIndex = 0;
	int32 BlackjackBet = 0;
	bool bBlackjackLive = false;
	bool bInsuranceOpen = false;
	TArray<int32> BlackjackSideStakes;
	int32 InsuranceStake = 0;
	void FinishBlackjackDealer(class UHavenWalletComponent* Wallet, const FString& Prefix);
	void SettleImmediateSideBets(class UHavenWalletComponent* Wallet, FString& SideLine);
	void SyncActiveHand();
	void AdvanceOrFinish(class UHavenWalletComponent* Wallet, const FString& Prefix);
	void PublishBlackjackView(const FString& Status);
	bool CanSplitActiveHand() const;
	bool CanDoubleActiveHand() const;
	bool CanHitActiveHand() const;
};
