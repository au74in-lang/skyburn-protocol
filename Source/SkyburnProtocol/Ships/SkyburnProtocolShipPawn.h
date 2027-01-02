// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Pawn.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Core/Interactable.h"
#include "Ships/SkyburnProtocolShipStats.h"
#include "SkyburnProtocolShipPawn.generated.h"

class UBoxComponent;
class UPhysicalMaterial;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UFloatingPawnMovement;
class UInventoryComponent;
class USkyburnProtocolShipCargoComponent;
class USkyburnProtocolShipHUDWidget;
class USkyburnProtocolShipTabletWidget;
class ASkyburnProtocolCharacter;
class ASkyburnProtocolStarMapActor;
struct FInputActionValue;

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolShipPawn : public APawn, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	ASkyburnProtocolShipPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ApplyShipId(ESkyburnProtocolShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ApplyResearchRanks(int32 Weapons, int32 Shields, int32 Engines, int32 Cargo);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SetOwnerController(AController* InController);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool TryEnter(ASkyburnProtocolCharacter* Character);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void RequestExit(bool bBail);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	ESkyburnProtocolShipId GetShipId() const { return ShipId; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	UInventoryComponent* GetCargo() const { return Cargo; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	USkyburnProtocolShipCargoComponent* GetShipCargo() const { return ShipCargo; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetEngineStartupProgress() const { return EngineStartupProgress; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool AreEnginesReady() const { return bEnginesReady; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsEngineStarting() const { return bEngineStarting; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	int32 GetActiveSeatIndex() const { return ActiveSeatIndex; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SwitchSeat();

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetBoostCooldownRemaining() const { return BoostCooldownRemaining; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Boost", meta = (ClampMin = "0.1"))
	float BoostDurationSeconds = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Boost", meta = (ClampMin = "0.0"))
	float BoostRegenDelaySeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Boost", meta = (ClampMin = "0.1"))
	float BoostRegenSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Boost", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BoostRestartFraction = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraArmLength = 2450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	FVector ShipCameraSocketOffset = FVector(0.f, 620.f, 300.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	FVector ShipCameraEnclosedSocketOffset = FVector(0.f, 340.f, 180.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraEnclosedArmScale = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraInitialPitch = -3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraMinPitch = -60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraMaxPitch = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraGroundClearance = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraBaseFOV = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraAimScale = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraBlendSeconds = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ShipCameraFreeLookSensitivity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ChasePositionLagSpeed = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera")
	float ChaseRotationLagSpeed = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera", meta = (ClampMin = "0.1", ClampMax = "0.5"))
	float ChaseShipScreenWidth = 0.225f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Camera", meta = (ClampMin = "0.0", ClampMax = "15.0"))
	float ChaseBoostFOVPush = 6.f;

	UFUNCTION(BlueprintCallable, Category = "Ship|Boost")
	float GetBoostFraction() const { return BoostFraction; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Boost")
	bool IsBoostActive() const { return bBoost; }

	UFUNCTION(BlueprintCallable, Category = "Ship|Boost")
	bool IsBoostDepleted() const { return bBoostLocked; }

	/** H in flight toggles position hold. Only a ship left with hover engaged stays in the air. */
	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ToggleHover();

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SetHoverEnabled(bool bEnable);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsHoverEngaged() const { return bHoverEngaged; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsAbandonedFalling() const { return bAbandonedFalling; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsLanded() const { return bLanded; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsGearDown() const { return bGearDown; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsExitHoldActive() const { return bExitHolding; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetExitHoldProgress() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetHullPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetShieldPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	float GetMaxShield() const { return MaxShield; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	FText GetShipDisplayName() const { return RuntimeStats.DisplayName; }

	UFUNCTION(BlueprintCallable, Category = "Ship")
	FText GetFlightPrompt() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool HasPilot() const { return StoredPilot != nullptr; }
	float GetInteractReach() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	bool IsOutsideAtmosphere() const;

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void SetFlightTestInputs(bool bEnable, float InForward, float InRight, float InLift, bool bInBoost);

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ForceEnginesReadyForTest();

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void UpdateChaseCamera(float DeltaSeconds);
	FVector GetHullCameraPivot() const;
	void RefreshShipCameraInteriors();

	struct FHangarCameraRegion
	{
		FTransform Transform;
		FVector Extent = FVector::ZeroVector;
		bool bRound = false;
	};
	TArray<FHangarCameraRegion> HangarCameraRegions;
	double NextHangarCameraScan = 0.0;
	float NormalShipCameraArm = 2250.f;
	FVector NormalShipCameraOffset = FVector(0.f, 0.f, 520.f);
	float NormalShipCameraLagSpeed = 6.5f;
	float ShipEnclosure = 0.f;
	bool bShipCameraCaptured = false;
	bool bEnclosedCameraInitialized = false;
	void Lift(const FInputActionValue& Value);
	void StartBoost();
	void StopBoost();
	void Fire();
	void StartExitHold();
	void StartSeatSwitchHold();
	void StopSeatSwitchHold();
	void StopExitHold();
	void Bail();
	void TogglePerspective();
	void FinishExit();
	void ToggleGear();
	void StartEngineHold();
	void StopEngineHold();
	void StartPrecision();
	void StopPrecision();
	void ToggleTablet();
public:
	void CloseTablet();
	FVector FindExitSpot(const AActor* Pilot, const TCHAR*& OutWhere) const;
	void UpdateFlipRecovery(float DeltaSeconds);
protected:
	bool IsTabletOpen() const { return bTabletOpen; }
	void ToggleLandedHold();
	void StowCargo();
	void DivePressed();
	void DiveReleased();

	void RefreshRuntimeStats(bool bWarmRestart);
	void ApplyHullVisuals();
	void ApplyHullVisualsInternal();
	void ApplyShipPawnCollision();
	void SimulateFlight(float DeltaSeconds);
	void UpdateLandingAndTakeoff(float DeltaSeconds);
	void UpdateEngineStartup(float DeltaSeconds);
	void UpdateAtmosphereExit(float DeltaSeconds);
	void UpdateCombatRegen(float DeltaSeconds);
	void UpdateGearAnimation(float DeltaSeconds);
	void UpdatePresentation(float DeltaSeconds);
	void UpdateLocalHud();
	void SendLocalInput();
	void PollFallbackKeys();
	bool TraceLandingSurface(FHitResult& OutHit) const;
	bool CanLandNow(const FHitResult& GroundHit) const;
	void EnterLandedState(const FHitResult& GroundHit);
	void BeginTakeoff();
	void CompleteAtmosphereExit();
	void OpenStarMapTransition();
	bool IsBeingChased() const;
	bool IsCombatAllowed() const;
	void ApplyShipDamage(float Damage, AActor* InstigatorActor);
	void SpawnManeuverFX();
	void EnsureLocalWidgets();
	void DestroyLocalWidgets();
	FVector GetAtmosphereOrigin() const;

	UFUNCTION(Server, Reliable)
	void ServerSetFlightInput(FVector2D InMove, float InLift, bool bInBoost, bool bInPrecision, bool bInEngineHold);

	UFUNCTION(Server, Reliable)
	void ServerFire();

	UFUNCTION(Server, Reliable)
	void ServerBail();

	UFUNCTION(Server, Reliable)
	void ServerFinishExit();

	UFUNCTION(Server, Reliable)
	void ServerToggleGear();

	UFUNCTION(Server, Reliable)
	void ServerCompleteAtmosphereExit();

	UFUNCTION(Server, Reliable)
	void ServerStowCargo();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayShipFeel(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UBoxComponent> Collision;

	// Vertical pawn-only barrier prevents walking or climbing onto the sloped hull.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UBoxComponent> PawnBarrier;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<class USphereComponent> InteractSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> HullMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> CanopyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> EngineLMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> EngineRMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> GearMesh;

	bool bImportedHull = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> GearNose;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> GearLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> GearRight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USpringArmComponent> CameraBoom;
	float ChaseOrbitYaw = 0.f;
	float ChaseOrbitPitch = 0.f;
	float ChaseIdleSeconds = 0.f;
	int32 FlipRockCount = 0;
	float FlipRockRoll = 0.f;
	float FlipRockSign = 1.f;
	int32 LastRockDir = 0;
	float FlippedSeconds = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UCameraComponent> CockpitCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UFloatingPawnMovement> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UInventoryComponent> Cargo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USkyburnProtocolShipCargoComponent> ShipCargo;

	UPROPERTY(ReplicatedUsing = OnRep_ShipId, BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float EngineStartupProgress = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bEnginesReady = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bEngineStarting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bLanded = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	bool bGearDown = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float Hull = 100.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float MaxHull = 100.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float Shield = 70.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	float MaxShield = 70.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship")
	FSkyburnProtocolShipResearchRanks ResearchRanks;

	UPROPERTY(Replicated)
	TObjectPtr<ASkyburnProtocolCharacter> StoredPilot;

	UPROPERTY(Replicated)
	float LastCombatWorldTime = -1000.f;

	UPROPERTY()
	TWeakObjectPtr<AController> OwningController;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolShipHUDWidget> ShipHud;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolShipTabletWidget> TabletWidget;

	UPROPERTY()
	TObjectPtr<ASkyburnProtocolStarMapActor> LocalStarMap;

	UFUNCTION()
	void OnRep_ShipId();

	FSkyburnProtocolShipRuntimeStats RuntimeStats;
	FVector FlightVelocity = FVector::ZeroVector;
	FVector2D MoveAxis = FVector2D::ZeroVector;
	float LiftAxis = 0.f;
	float DiveAxis = 0.f;
	bool bBoost = false;
	bool bPrecision = false;
	bool bEngineHold = false;
	bool bExitHolding = false;
	bool bSeatSwitchHolding = false;
	float SeatSwitchHoldTime = 0.f;
	int32 ActiveSeatIndex = 0;
	float BoostBurstRemaining = 0.f;
	float BoostCooldownRemaining = 0.f;
	bool bTabletOpen = false;
	bool bHoldOpen = false;
	bool bFirstPerson = false;
	bool bAtmosphereExitDone = false;
	bool bExtractNotified = false;
	float ExitHoldTime = 0.f;
	float AtmosphereHoldTime = 0.f;
	float TakeoffGraceRemaining = 0.f;
	float TimeSinceCombat = 100.f;
	float LastEngineStopTime = -1000.f;
	float LastFireTime = -100.f;
	float GearAlpha = 1.f;
	bool bManualGearExtended = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ship|Landing Gear", meta = (ClampMin = "0.0"))
	float GearHoverDeployHeight = 400.f;
	float ExhaustTimer = 0.f;
	float ManeuverTimer = 0.f;
	float EngineAudioTimer = 0.f;

	// GB-37 flight feel & visual banking/hover bob state
	float HoverBobTime = 0.f;
	float VisualBankRoll = 0.f;
	float VisualPitchTilt = 0.f;
	float PrevActorYaw = 0.f;
	float DustRingTimer = 0.f;
	bool bHullBaseCaptured = false;
	FVector BaseHullRelLoc = FVector::ZeroVector;
	FRotator BaseHullRelRot = FRotator::ZeroRotator;

	UFUNCTION(Server, Reliable)
	void ServerSetHoverEnabled(bool bEnable);

	void UpdateBoostPool(float DeltaSeconds);
	void StartAbandonedFall();
	void UpdateAbandonedFall(float DeltaSeconds);
	void StopAbandonedFall(bool bSettle);

	UPROPERTY(Replicated)
	float BoostFraction = 1.f;

	UPROPERTY(Replicated)
	bool bBoostLocked = false;

	UPROPERTY(Replicated)
	bool bHoverEngaged = false;

	bool bBoostInput = false;
	float BoostTimeSinceUse = 0.f;
	FVector HoverHoldLocation = FVector::ZeroVector;
	float HoverHoldYaw = 0.f;

	bool bAbandonedFalling = false;
	float AbandonedFallTime = 0.f;
	float AbandonedSettleTime = 0.f;
	float AbandonedSlowTime = 0.f;
	float SavedLinearDamping = 0.01f;
	float SavedAngularDamping = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalMaterial> AbandonedPhysicalMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalMaterial> SavedPhysicalMaterial;

	bool bChaseInitialized = false;
	float ShipCameraAimAlpha = 0.f;
	bool bShipCameraFreeLook = false;
	bool bShipCameraPreserveControl = false;
	FVector ChasePivotOffset = FVector::ZeroVector;
	FVector ChaseSmoothedPivot = FVector::ZeroVector;
	FRotator ChaseSmoothedRotation = FRotator::ZeroRotator;
	float ChaseLookAheadYaw = 0.f;
	float ChasePreviousYaw = 0.f;

	bool bTestInputOverride = false;
	float TestForward = 0.f;
	float TestRight = 0.f;
	float TestLift = 0.f;
	bool bTestBoost = false;
};
