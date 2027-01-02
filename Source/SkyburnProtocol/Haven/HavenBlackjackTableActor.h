// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenStationActor.h"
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
	FString GetTableStatus() const { return StatusLine; }
	bool IsOccupiedBy(const APawn* Pawn) const;
	int32 GetSelectedHint() const { return 0; }

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	void BuildTable();
	void RefreshFelt();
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
	TArray<FName> SideIds;
};
