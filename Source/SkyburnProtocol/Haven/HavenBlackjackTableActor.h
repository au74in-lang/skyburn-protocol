// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenStationActor.h"
#include "Haven/HavenBlackjackRules.h"
#include <random>
#include "Components/PrimitiveComponent.h"
#include "HavenBlackjackTableActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class APawn;
class UHavenWalletComponent;

UENUM()
enum class EHavenBlackjackPhase : uint8
{
	Betting,
	Insurance,
	Playing,
	Resolved
};

struct FHavenTableHand
{
	TArray<int32> Ranks;
	TArray<int32> Suits;
	int32 Bet = 0;
	bool bFromSplit = false;
	bool bDoubled = false;
	bool bDone = false;
};

/** Automated blackjack table. No dealer NPC. Server owns the shoe and walk-away resolution. */
UCLASS()
class SKYBURNPROTOCOL_API AHavenBlackjackTableActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenBlackjackTableActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Sit(APawn* Pawn);
	void Leave(APawn* Pawn);
	bool HandleWorldClick(APawn* Pawn, FName HitId, int32 SelectedChip, bool bRemove);
	FName FindHitId(const UPrimitiveComponent* HitComp) const;
	FVector GetSeatCameraLocation() const;
	FRotator GetSeatCameraRotation() const;
	void SetSelectedChipVisual(int32 Chip);
	FString GetTableStatus() const { return StatusLine; }
	bool IsOccupiedBy(const APawn* Pawn) const;
	int32 GetSelectedHint() const { return 0; }

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	void BuildTable();
	void RefreshFelt();
	bool IsControlEnabled(FName Id) const;
	bool HasAnyBet() const;
	UStaticMeshComponent* MakeVisual(const TCHAR* Shape, const FVector& Location, const FVector& Size, const TCHAR* Material);
	UStaticMeshComponent* MakeChip(int32 Denomination, const FVector& Location, float Scale);
	void BuildSeatChipStacks();
	void RefreshChipDisplays();
	void BeginPayoutFlight(int32 Amount);
	void TickPayoutFlight(float DeltaSeconds);
	UTextRenderComponent* MakeTableLabel(const FVector& Location, float Size, const FString& Value);
	FHavenCard DrawShoeCard();
	void ShuffleShoe();
	void StartShuffleAnimation();
	void TickShuffle(float DeltaSeconds);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShuffle(float Seconds);
	void DealIfReady();
	void AutoStandAndResolve(APawn* Pawn);
	void ResolveDealer(UHavenWalletComponent* Wallet);
	void SettleSideBets(UHavenWalletComponent* Wallet);
	bool CanHit() const;
	bool CanDouble() const;
	bool CanSplit() const;
	UHavenWalletComponent* WalletOf(APawn* Pawn) const;
	int32 HandValue(const TArray<int32>& Ranks) const;

	UPROPERTY()
	TMap<FName, TObjectPtr<UPrimitiveComponent>> ClickTargets;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ChipStacks;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HouseChipLayers;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SeatChipStacks;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SeatChipLayers;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BetChipVisuals;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PayoutChips;
	TArray<int32> SeatChipDenoms;
	int32 SelectedChipDenom = 1000;
	int32 LastSeenChipValue = -1;
	float PayoutElapsed = 0.f;
	bool bPayoutFlying = false;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> TableText;

	UPROPERTY(Replicated)
	EHavenBlackjackPhase Phase = EHavenBlackjackPhase::Betting;

	UPROPERTY(Replicated)
	FString StatusLine;

	UPROPERTY(Replicated)
	int32 MainBet = 0;

	UPROPERTY(Replicated)
	int32 PlayerValue = 0;

	UPROPERTY(Replicated)
	int32 DealerShown = 0;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CardVisuals;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> CardLabels;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BetVisuals;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> VisualMaterials;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ControlVisuals;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> ControlLabels;
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> TimerText;
	UPROPERTY()
	TObjectPtr<UWidgetComponent> TimerWidget;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> HandTotals;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SelectedChipGlow;
	TObjectPtr<UTextRenderComponent> ChipReadout;
	TArray<int32> MainBetChipHistory;
	TArray<TArray<int32>> SideBetChipHistory;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ActiveHandGlow;
	UPROPERTY()
	TMap<TObjectPtr<UPrimitiveComponent>, FName> ExtraControls;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ControlLitMaterial;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> ControlDimMaterial;

	TArray<FName> ControlActions;
	TArray<int32> ControlStates;
	float ClosedDisplayRemaining = 0.f;

	TArray<FHavenTableHand> FinalHands;
	FString LastVisualState;

	TWeakObjectPtr<APawn> Occupant;
	TArray<int32> SideStakes;
	TArray<int32> PlayerRanks;
	TArray<int32> PlayerSuits;
	TArray<int32> DealerRanks;
	TArray<int32> DealerSuits;
	TArray<FHavenTableHand> Hands;
	int32 ActiveHandIndex = 0;
	int32 InsuranceStake = 0;
	bool bInsuranceOpen = false;
	float DealCountdown = -1.f;
	int32 DevNextHand = 0;
	int32 ActiveDevHand = -1;
	int32 DevDrawCount = 0;
	bool bDevDealerDraw = false;
	TArray<FHavenCard> ShoeCards;
	std::mt19937 ShoeRng;
	int32 ShoeIndex = 0;
	int32 ShoeCutIndex = 0;
	bool bCutCardReached = false;
	bool bShufflePending = false;
	float ShuffleDelay = 0.f;
	UPROPERTY(Replicated)
	bool bShuffling = false;
	float ShuffleRemaining = 0.f;
	float ShuffleDuration = 4.f;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ShuffleCards;
	TArray<FName> SideIds;
};
