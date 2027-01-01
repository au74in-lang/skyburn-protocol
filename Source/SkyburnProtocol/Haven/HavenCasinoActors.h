// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenStationActor.h"
#include "Core/SkyburnProtocolTypes.h"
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

UCLASS()
class SKYBURNPROTOCOL_API AHavenCasinoTableActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenCasinoTableActor();
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Blackjack;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenSlotMachineActor : public AHavenStationActor
{
	GENERATED_BODY()

public:
	AHavenSlotMachineActor();
	virtual void BeginPlay() override;

protected:
	virtual void HandleInteract(APawn* InstigatorPawn) override;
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
