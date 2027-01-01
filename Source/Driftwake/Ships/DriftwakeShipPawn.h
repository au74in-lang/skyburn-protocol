// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeShipPawn.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UFloatingPawnMovement;
class UInventoryComponent;
class ADriftwakeCharacter;
struct FInputActionValue;

UCLASS()
class DRIFTWAKE_API ADriftwakeShipPawn : public APawn
{
	GENERATED_BODY()

public:
	ADriftwakeShipPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ApplyShipId(EDriftwakeShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SetOwnerController(AController* InController);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool TryEnter(ADriftwakeCharacter* Character);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void RequestExit(bool bBail);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	EDriftwakeShipId GetShipId() const { return ShipId; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	UInventoryComponent* GetCargo() const { return Cargo; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetEngineStartupProgress() const { return EngineStartupProgress; }

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Lift(const FInputActionValue& Value);
	void StartBoost();
	void StopBoost();
	void Fire();
	void StartExitHold();
	void StopExitHold();
	void Bail();
	void TogglePerspective();
	void FinishExit();
	void UpdateAtmosphereExit(float DeltaSeconds);
	bool IsAboveAtmosphere() const;

	UFUNCTION(Server, Reliable)
	void ServerFire();

	UFUNCTION(Server, Reliable)
	void ServerBail();

	UFUNCTION(Server, Reliable)
	void ServerFinishExit();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UBoxComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> HullMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UCameraComponent> CockpitCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UFloatingPawnMovement> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UInventoryComponent> Cargo;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	EDriftwakeShipId ShipId = EDriftwakeShipId::LoanSkiff;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float EngineStartupProgress = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bEnginesReady = false;

	UPROPERTY()
	TWeakObjectPtr<ADriftwakeCharacter> StoredPilot;

	UPROPERTY()
	TWeakObjectPtr<AController> OwningController;

	FVector2D MoveAxis = FVector2D::ZeroVector;
	float LiftAxis = 0.f;
	bool bBoost = false;
	bool bExitHolding = false;
	float ExitHoldTime = 0.f;
	bool bFirstPerson = false;
	float AtmosphereAltitude = 18000.f;
	float EngineStartupSeconds = 4.8f;
	bool bHasWeapons = false;
	float WeaponDamage = 0.f;
	float CruiseSpeed = 5200.f;
	float BoostSpeed = 10000.f;
	float ExhaustTimer = 0.f;
};
