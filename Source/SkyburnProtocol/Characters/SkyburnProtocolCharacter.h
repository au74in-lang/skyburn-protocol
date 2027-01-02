// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UVaultComponent;
class UInventoryComponent;
class UAbilitySystemComponent;
class UInputAction;
class UMotionWarpingComponent;
class USkyburnProtocolCameraShake;
class USkyburnProtocolWeaponComponent;
class UAnimSequence;
class USkyburnProtocolHitboxComponent;
struct FInputActionValue;

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ASkyburnProtocolCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall Damage", meta = (ClampMin = "0.0"))
	float FallDamageMinHeight = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall Damage", meta = (ClampMin = "1.0"))
	float FallDamageLethalHeight = 1500.f;

	void BeginFallTracking(float StartZ)
	{
		bTrackingFall = true;
		FallPeakZ = StartZ;
		LastFallSpeed = 0.f;
	}

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ResetForRespawn();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	UInventoryComponent* GetInventory() const;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	USkyburnProtocolWeaponComponent* GetWeapon() const { return WeaponComponent; }

	/** Other players see the body and held item, never rarity or backpack. */
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	FName GetVisibleHeldItemId() const;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetCameraFOV(float NewFOV);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	float GetCameraFOV() const { return CameraFOV; }
	void SetCameraPreset(int32 Preset);
	int32 GetCameraPreset() const { return CameraPreset; }
	void ToggleCameraPreset();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetHeadBob(ESkyburnProtocolHeadBob NewHeadBob);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	ESkyburnProtocolHeadBob GetHeadBob() const { return HeadBob; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsSprinting() const { return bSprinting; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsADS() const { return bADS; }
	bool IsGunDrawn() const;
	UFUNCTION(BlueprintCallable, Category = "Camera")
	FVector GetWeaponMuzzleLocation() const;
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsVaulting() const { return bVaulting; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsHitReacting() const { return bHitReact; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	FText GetInteractPrompt() const { return CachedInteractPrompt; }

	float GetPlateUseProgress() const { return PlateUseProgress; }
	float GetCrouchPoseAlpha() const { return CrouchPoseAlpha; }

	void NotifyHitReact(float Damage);
	void NotifyLandedFeel();
	void RefreshAppearance();
	UMotionWarpingComponent* GetMotionWarping() const { return MotionWarping; }

	UFUNCTION(Server, Reliable)
	void ServerFire();

	UFUNCTION(Server, Reliable)
	void ServerReload();

protected:
	void InitAbilityActor();
	void GrantCombatAbilities();
	void BindInput(UInputComponent* PlayerInputComponent);
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartJump();
	void StopJump();
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();
	void StartADS();
	void StopADS();
	void StartAltFreeLook();
	void StopAltFreeLook();
	void BeginFreeLook(bool bFromAlt);
	void EndFreeLook(bool bFromAlt);
	void TickFreeLook(float DeltaSeconds);
	void ClampOnFootPitch();
	void TogglePerspective();
	void SwapShoulder();
	void Interact();
	void StopInteract();
	void Fire();
	void Reload();
	void StartPlateUse();
	void CancelPlateUse();
	void PingCrosshair();
	void SelectHotbar(const FInputActionValue& Value, int32 Index);
	void CycleHotbar(const FInputActionValue& Value);

	UFUNCTION(Server, Reliable)
	void ServerInteract();

	UFUNCTION(Server, Reliable)
	void ServerStopInteract();

	UFUNCTION(Server, Reliable)
	void ServerSelectHotbar(int32 Index);

	UFUNCTION(Server, Reliable)
	void ServerStartPlateUse();

	UFUNCTION(Server, Reliable)
	void ServerCancelPlateUse();

	UFUNCTION(Client, Unreliable)
	void ClientPlayHitFeel(float Damage);

	UFUNCTION(Client, Unreliable)
	void ClientPlayFireFeel();

	UFUNCTION(Client, Reliable)
	void ClientApplyRecoil(FRotator Recoil);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayWorldFeel(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location);

	void HandleDeath(AController* Killer);
	void ApplyCameraMode();
	void ApplyCameraPreset();
	void UpdateOnFootCamera(float DeltaSeconds);
	void ApplyFreeLookBoom();
	FVector GetCameraShoulderOffset() const;
	void ApplyHeadBob(float DeltaSeconds);
	void UpdateJumpFeel(float DeltaSeconds);
	void TryCommitJump();
	void ApplyCameraShake(float DeltaSeconds);
	void TryLoadMannequin();
	void UpdateLocomotionClip();
	void PlayLocalRumble(float Intensity, float Duration);
	void UpdateFootsteps(float DeltaSeconds);
	void UpdateMoveSpeed();
	bool IsSprintForward() const;
	void UpdateInteractPrompt();
	void TrySprintVault();
	void ApplyFallDamage(float DropHeight);
	void TickVitals(float DeltaSeconds);
	void TickPlateUse(float DeltaSeconds);
	void TickCrouchPose(float DeltaSeconds);
	void SyncMeshToCapsule();
	void BindCrouchPose();
	void HandleBonesFinalized();
	bool CanRepairPlate() const;

	UPROPERTY()
	TObjectPtr<UAnimSequence> CurrentLocomotionClip;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterArmLength = 250.f;

	/** Offset for the right shoulder; X swaps the Y sign. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	FVector ShooterSocketOffset = FVector(0.f, 65.f, 50.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterCameraPivotHeight = 66.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterCameraPitch = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterBaseFOV = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterADSFOV = 65.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterADSArmLength = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterADSOffsetY = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterCameraInterpSpeed = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	float ShooterCameraProbeSize = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	FName ShooterMuzzleSocket = FName(TEXT("Muzzle"));

	/** Character-space offset from the right hand when no weapon muzzle socket exists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	FVector ShooterHandMuzzleOffset = FVector(35.f, 0.f, 5.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Shooter Camera")
	FVector ShooterFallbackMuzzleOffset = FVector(60.f, 25.f, 45.f);

	/** True: use the camera values set on this Blueprint or placed instance (arm length, socket offset, camera rotation, FOV) and never overwrite them at runtime. Wall/ceiling pull-in, pitch limits, free look and ADS still apply relative to those values. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera")
	bool bUseManualCameraSettings = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera", meta = (ClampMin = "-89.0", ClampMax = "0.0"))
	float ManualPitchMin = -30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float ManualPitchMax = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera", meta = (ClampMin = "-89.0", ClampMax = "0.0"))
	float ManualADSPitchMin = -45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float ManualADSPitchMax = 40.f;

	/** Free look may tilt the view this many degrees up or down from the pitch when free look began. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skyburn|Camera", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float FreeLookTiltLimit = 15.f;

	FVector ManualShoulderOffset = FVector::ZeroVector;
	FRotator ManualCameraRotation = FRotator::ZeroRotator;
	bool bManualCameraCaptured = false;
	void CaptureManualCameraSettings();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UVaultComponent> VaultComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UMotionWarpingComponent> MotionWarping;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USkyburnProtocolWeaponComponent> WeaponComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USkyburnProtocolHitboxComponent> HitboxComponent;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolCameraShake> CameraShake;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bDead = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bFirstPerson = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bRightShoulder = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bADS = false;

	bool bFreeLook = false;
	bool bFreeLookAlt = false;
	bool bFreeLookRMB = false;
	bool bFreeLookReturning = false;
	float FreeLookLockedYaw = 0.f;
	float FreeLookLockedPitch = 0.f;
	float FreeLookReturnElapsed = 0.f;
	float FreeLookReturnStartYaw = 0.f;
	float FreeLookStartPitch = 0.f;
	float FreeLookReturnStartPitch = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bSprinting = false;

	/** 0 = unspecified, 1 = male presentation, 2 = female presentation. Same height and hitboxes. */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	uint8 BodyPresentation = 1;

	float WalkSpeed = 330.f;
	float SprintSpeed = 600.f;
	float ADSSpeed = 330.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraFOV = 88.f;
	int32 CameraPreset = 1;
	float EnclosedAlpha = 0.f;
	float SmoothedCamDist = -1.f;
	float CamClearSeconds = 0.f;
	bool bFreeLookBoomActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	ESkyburnProtocolHeadBob HeadBob = ESkyburnProtocolHeadBob::None;

	bool bShooterCameraInitialized = false;
	float ShooterCurrentShoulderY = 65.f;
	void UpdateShooterCamera(float DeltaSeconds);

	float HeadBobTime = 0.f;
	FVector HeadBobOffset = FVector::ZeroVector;

	float CoyoteTimeRemaining = 0.f;
	float JumpBufferRemaining = 0.f;
	float HitReactRemaining = 0.f;
	float HitStopRemaining = 0.f;
	float FireAnticipationRemaining = 0.f;
	float FootstepDistance = 0.f;
	float LastFallSpeed = 0.f;
	float FallPeakZ = 0.f;
	bool bTrackingFall = false;
	bool bDeathVisualActive = false;
	bool bDeathRagdoll = false;
	float DeathPoseTime = 0.f;
	FTransform DeathMeshTransform;
	void ApplyDeathVisual();
	void UpdateDeathVisual(float DeltaSeconds);
	bool bWasInAir = false;
	bool bAbilitiesGranted = false;
	bool bInteractHeld = false;
	bool bShipEnterPending = false;
	float ShipEnterHoldTime = 0.f;
	void TickShipEnterHold(float DeltaSeconds);
	bool IsNearEnterableShip() const;
	FText CachedInteractPrompt;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	float PlateUseProgress = 0.f;

	float CrouchPoseAlpha = 0.f;
	float CrouchClipTime = 0.f;
	bool bPlateUseActive = false;
	FDelegateHandle CrouchPoseHandle;

	UPROPERTY()
	TObjectPtr<UAnimSequence> CrouchIdleClip;

	UPROPERTY()
	TObjectPtr<UAnimSequence> CrouchWalkClip;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bVaulting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	bool bHitReact = false;

	static constexpr float CoyoteTimeSeconds = 0.12f;
	static constexpr float JumpBufferSeconds = 0.12f;
	static constexpr float FireAnticipationSeconds = 0.045f;
};
