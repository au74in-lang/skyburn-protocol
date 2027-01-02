// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenStationActor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Components/PrimitiveComponent.h"
#include "HavenCasinoActors.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API AHavenCasinoDealerActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenCasinoDealerActor();
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Blackjack;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

class UTextRenderComponent;
class UPrimitiveComponent;
class ASkyburnProtocolPlayerState;

UCLASS()
class SKYBURNPROTOCOL_API AHavenCasinoTableActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenCasinoTableActor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Blackjack;

	void Leave(APawn* Pawn);
	bool HandleWorldClick(APawn* Pawn, FName HitId, int32 SelectedChip);
	FName FindHitId(const UPrimitiveComponent* HitComp) const;
	FVector GetSeatCameraLocation() const;
	FRotator GetSeatCameraRotation() const;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	void BuildDice();
	void FinishRoll();
	void RefreshDiceText();

	UPROPERTY()
	TMap<FName, TObjectPtr<UPrimitiveComponent>> ClickTargets;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> TableText;

	UPROPERTY(Replicated)
	FString StatusLine;

	TWeakObjectPtr<APawn> Occupant;
	TWeakObjectPtr<ASkyburnProtocolPlayerState> DicePlayer;
	int32 PendingBet = 0;
	int32 PendingChoice = -1;
	float RollRemaining = -1.f;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenSlotMachineActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenSlotMachineActor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Leave(APawn* Pawn);
	bool HandleWorldClick(APawn* Pawn, FName HitId);
	FName FindHitId(const UPrimitiveComponent* HitComp) const;
	FVector GetSeatCameraLocation() const;
	FRotator GetSeatCameraRotation() const;
	bool IsSpinning() const { return SpinRemaining > 0.f; }

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	void BuildMachine();
	void StartSpin(APawn* Pawn);
	void FinishSpin();
	void RefreshScreen();
	void StepBet(int32 Direction);
	int32 CurrentBetAmount() const;

	UPROPERTY()
	TMap<FName, TObjectPtr<UPrimitiveComponent>> ClickTargets;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> ReelA;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> ReelB;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> ReelC;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Lever;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> ScreenText;

	UPROPERTY(Replicated)
	int32 BetIndex = 0;

	UPROPERTY(Replicated)
	int32 LastPayout = 0;

	UPROPERTY(Replicated)
	FString ScreenLine;

	UPROPERTY(Replicated)
	int32 ReelSymbolA = 0;

	UPROPERTY(Replicated)
	int32 ReelSymbolB = 0;

	UPROPERTY(Replicated)
	int32 ReelSymbolC = 0;

	TWeakObjectPtr<APawn> Occupant;
	TWeakObjectPtr<APawn> SpinPawn;
	TWeakObjectPtr<class ASkyburnProtocolPlayerState> SpinPlayer;
	int32 LockedBet = 0;
	float SpinRemaining = -1.f;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenCosmeticsKioskActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenCosmeticsKioskActor();
	virtual void BeginPlay() override;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenQuestTerminalActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenQuestTerminalActor();
	virtual void BeginPlay() override;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenQuestGiverActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenQuestGiverActor();
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bEnabledNPC = true;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenMarketStallActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenMarketStallActor();
	virtual void BeginPlay() override;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenSeatActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenSeatActor();
	virtual void BeginPlay() override;
	void SetOccupiedBy(APawn* Pawn, bool bSit);
	bool IsOccupied() const { return Occupant.IsValid(); }

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	TWeakObjectPtr<APawn> Occupant;
	FTransform SavedPawnTransform;
};
