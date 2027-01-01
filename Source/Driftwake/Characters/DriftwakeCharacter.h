// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UVaultComponent;
class UInventoryComponent;
class UAbilitySystemComponent;
class UInputAction;
class UMotionWarpingComponent;
class UDriftwakeCameraShake;
struct FInputActionValue;

UCLASS()
class DRIFTWAKE_API ADriftwakeCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ADriftwakeCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual bool CanJumpInternal_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ResetForRespawn();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	UInventoryComponent* GetInventory() const;

	/** Other players see the body and held item, never rarity or backpack. */
	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	FName GetVisibleHeldItemId() const;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetCameraFOV(float NewFOV);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	float GetCameraFOV() const { return CameraFOV; }

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetHeadBob(EDriftwakeHeadBob NewHeadBob);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	EDriftwakeHeadBob GetHeadBob() const { return HeadBob; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsSprinting() const { return bSprinting; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsADS() const { return bADS; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsVaulting() const { return bVaulting; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsHitReacting() const { return bHitReact; }

	void NotifyHitReact(float Damage);
	void NotifyLandedFeel();
	UMotionWarpingComponent* GetMotionWarping() const { return MotionWarping; }

protected:
	void InitAbilityActor();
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
	void TogglePerspective();
	void SwapShoulder();
	void Interact();
	void Fire();
	void SelectHotbar(const FInputActionValue& Value, int32 Index);

	UFUNCTION(Server, Reliable)
	void ServerInteract();

	UFUNCTION(Server, Reliable)
	void ServerFire();

	UFUNCTION(Server, Reliable)
	void ServerSelectHotbar(int32 Index);

	UFUNCTION(Client, Unreliable)
	void ClientPlayHitFeel(float Damage);

	UFUNCTION(Client, Unreliable)
	void ClientPlayFireFeel();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayWorldFeel(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location);

	void HandleDeath(AController* Killer);
	void ApplyCameraMode();
	void ApplyHeadBob(float DeltaSeconds);
	void UpdateJumpFeel(float DeltaSeconds);
	void TryCommitJump();
	void ApplyCameraShake(float DeltaSeconds);
	void TryLoadMannequin();
	void PlayLocalRumble(float Intensity, float Duration);
	void UpdateFootsteps(float DeltaSeconds);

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

	UPROPERTY()
	TObjectPtr<UDriftwakeCameraShake> CameraShake;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bDead = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bFirstPerson = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bRightShoulder = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bADS = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bSprinting = false;

	/** 0 = unspecified, 1 = male presentation, 2 = female presentation. Same height and hitboxes. */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Driftwake")
	uint8 BodyPresentation = 1;

	float WalkSpeed = 600.f;
	float SprintSpeed = 920.f;
	float ADSSpeed = 345.f;

	/** Third-person and first-person field of view. Default 103. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraFOV = 103.f;

	/** Head bob amount. Default Low. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	EDriftwakeHeadBob HeadBob = EDriftwakeHeadBob::Low;

	float HeadBobTime = 0.f;
	FVector HeadBobOffset = FVector::ZeroVector;

	float CoyoteTimeRemaining = 0.f;
	float JumpBufferRemaining = 0.f;
	float HitReactRemaining = 0.f;
	float HitStopRemaining = 0.f;
	float FireAnticipationRemaining = 0.f;
	float FootstepDistance = 0.f;
	float LastFireTime = -100.f;
	bool bWasInAir = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bVaulting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	bool bHitReact = false;

	static constexpr float CoyoteTimeSeconds = 0.12f;
	static constexpr float JumpBufferSeconds = 0.12f;
	static constexpr float FireAnticipationSeconds = 0.045f;
};
