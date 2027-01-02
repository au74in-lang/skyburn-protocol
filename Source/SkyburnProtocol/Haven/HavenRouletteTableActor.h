// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenStationActor.h"
#include "Haven/HavenTypes.h"
#include "HavenRouletteTableActor.generated.h"

class UTextRenderComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;
class APawn;
class UHavenWalletComponent;

USTRUCT()
struct FHavenRouletteSpot
{
	GENERATED_BODY()

	UPROPERTY()
	FName SpotId = NAME_None;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Mesh;

	FVector LocalLocation = FVector::ZeroVector;
};

/** Automated shared roulette table. No dealer. */
UCLASS()
class SKYBURNPROTOCOL_API AHavenRouletteTableActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenRouletteTableActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool TryPlaceChip(APawn* Bettor, FName SpotId, int32 Amount, FText& OutError);
	bool TryClearBets(APawn* Bettor, FText& OutError);
	bool TryRemoveChip(APawn* Bettor, FName SpotId, int32 Amount, FText& OutError);
	FName FindSpotFromHit(const UPrimitiveComponent* HitComp) const;
	void HighlightSpot(FName SpotId);
	int32 GetPlayerTotalBet(int32 PlayerId) const;
	FString GetWinnersBanner() const;
	FVector GetLayoutCameraLocation() const;
	FVector GetWheelCameraLocation() const;
	FString GetBoardStatus() const;
	EHavenRoulettePhase GetPhase() const { return Phase; }

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	void BuildLayout();
	void AddSpot(FName SpotId, const FVector& Local, const FVector& Scale, const FLinearColor& Color);
	void AdvancePhase();
	void ResolveSpin();
	void PayBets();
	void RefreshChips();
	void RefreshBoard();
	int32 PayoutFor(FName SpotId, int32 Amount, int32 Winning) const;
	bool SpotWins(FName SpotId, int32 Winning) const;
	int32 PlayerStakeOnTable(int32 PlayerId) const;
	UHavenWalletComponent* WalletOf(APawn* Pawn) const;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Wheel;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Ball;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> BoardText;

	UPROPERTY()
	TArray<FHavenRouletteSpot> Spots;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ChipMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> SelectStacks;

	UPROPERTY(Replicated)
	EHavenRoulettePhase Phase = EHavenRoulettePhase::Betting;

	UPROPERTY(Replicated)
	float PhaseTimeRemaining = 20.f;

	UPROPERTY(Replicated)
	int32 WinningNumber = -1;

	UPROPERTY(Replicated)
	TArray<FHavenRouletteBet> Bets;

	UPROPERTY(Replicated)
	FString LastResultLine;
};
