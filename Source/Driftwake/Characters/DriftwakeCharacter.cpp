// Copyright Driftwake. All Rights Reserved.

#include "Characters/DriftwakeCharacter.h"
#include "Characters/VaultComponent.h"
#include "Core/Interactable.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Raids/DeathLootBag.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Raids/RespawnSubsystem.h"
#include "Input/DriftwakeInputConfig.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Loot/HomesteadPlot.h"
#include "World/DestructibleProp.h"
#include "Characters/Animation/DriftwakeAnimInstance.h"
#include "Characters/Feel/DriftwakeCameraShake.h"
#include "Audio/DriftwakeAudioLibrary.h"
#include "VFX/DriftwakeFXLibrary.h"
#include "MotionWarpingComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "AbilitySystemComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ADriftwakeCharacter::ADriftwakeCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	GetCapsuleComponent()->InitCapsuleSize(DriftwakeConstants::CharacterCapsuleRadius, DriftwakeConstants::CharacterCapsuleHalfHeight);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	GetCharacterMovement()->JumpZVelocity = DriftwakeConstants::JumpVelocity;
	GetCharacterMovement()->AirControl = 0.23f;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = DriftwakeConstants::CrouchSpeed;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(60.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 320.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 60.f);
	CameraBoom->bEnableCameraLag = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(DriftwakeConstants::DefaultCameraFOV);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetActive(false);
	FirstPersonCamera->SetFieldOfView(DriftwakeConstants::DefaultCameraFOV);

	CameraFOV = DriftwakeConstants::DefaultCameraFOV;
	HeadBob = EDriftwakeHeadBob::Low;

	VaultComponent = CreateDefaultSubobject<UVaultComponent>(TEXT("VaultComponent"));
	MotionWarping = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));

	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -DriftwakeConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimInstanceClass(UDriftwakeAnimInstance::StaticClass());
}

void ADriftwakeCharacter::BeginPlay()
{
	Super::BeginPlay();
	TryLoadMannequin();
	ApplyCameraMode();
	InitAbilityActor();
	CameraShake = NewObject<UDriftwakeCameraShake>(this, TEXT("CameraShake"));
}

void ADriftwakeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ApplyHeadBob(DeltaSeconds);
	UpdateJumpFeel(DeltaSeconds);
	ApplyCameraShake(DeltaSeconds);
	UpdateFootsteps(DeltaSeconds);

	if (HitReactRemaining > 0.f)
	{
		HitReactRemaining -= DeltaSeconds;
		if (HitReactRemaining <= 0.f)
		{
			bHitReact = false;
		}
	}

	if (HitStopRemaining > 0.f)
	{
		HitStopRemaining -= DeltaSeconds;
		CustomTimeDilation = HitStopRemaining > 0.f ? 0.08f : 1.f;
	}

	if (FireAnticipationRemaining > 0.f)
	{
		FireAnticipationRemaining -= DeltaSeconds;
		if (FireAnticipationRemaining <= 0.f)
		{
			ServerFire();
		}
	}

	if (bVaulting && GetCharacterMovement() && !GetCharacterMovement()->IsFalling())
	{
		bVaulting = false;
	}

	if (HasAuthority() && !bDead)
	{
		if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
		{
			if (const UDriftwakeAttributeSet* Attr = ASC->GetSet<UDriftwakeAttributeSet>())
			{
				if (Attr->GetHealth() <= 0.f)
				{
					HandleDeath(nullptr);
				}
			}
		}
	}
}

void ADriftwakeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakeCharacter, bDead);
	DOREPLIFETIME(ADriftwakeCharacter, bFirstPerson);
	DOREPLIFETIME(ADriftwakeCharacter, bRightShoulder);
	DOREPLIFETIME(ADriftwakeCharacter, bADS);
	DOREPLIFETIME(ADriftwakeCharacter, bSprinting);
	DOREPLIFETIME(ADriftwakeCharacter, BodyPresentation);
	DOREPLIFETIME(ADriftwakeCharacter, bVaulting);
	DOREPLIFETIME(ADriftwakeCharacter, bHitReact);
}

UAbilitySystemComponent* ADriftwakeCharacter::GetAbilitySystemComponent() const
{
	if (const ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		return PS->GetAbilitySystemComponent();
	}
	return nullptr;
}

UInventoryComponent* ADriftwakeCharacter::GetInventory() const
{
	if (const ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		return PS->GetInventory();
	}
	return nullptr;
}

FName ADriftwakeCharacter::GetVisibleHeldItemId() const
{
	if (UInventoryComponent* Inv = GetInventory())
	{
		return Inv->GetVisibleHeldItemId();
	}
	return NAME_None;
}

void ADriftwakeCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitAbilityActor();
}

void ADriftwakeCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitAbilityActor();
}

void ADriftwakeCharacter::InitAbilityActor()
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		if (UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent())
		{
			ASC->InitAbilityActorInfo(PS, this);
			if (HasAuthority())
			{
				if (UDriftwakeAttributeSet* Attr = PS->GetAttributeSet())
				{
					if (Attr->GetMaxHealth() <= 0.f)
					{
						Attr->ResetToSpawnDefaults();
					}
				}
			}
		}
	}
}

void ADriftwakeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BindInput(PlayerInputComponent);
}

void ADriftwakeCharacter::BindInput(UInputComponent* PlayerInputComponent)
{
	ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	UDriftwakeInputConfig* Config = PC->GetInputConfig();
	if (!Config)
	{
		return;
	}
	Config->EnsureReady(PC);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(Config->Move, ETriggerEvent::Triggered, this, &ADriftwakeCharacter::Move);
		EIC->BindAction(Config->Look, ETriggerEvent::Triggered, this, &ADriftwakeCharacter::Look);
		EIC->BindAction(Config->Jump, ETriggerEvent::Started, this, &ADriftwakeCharacter::StartJump);
		EIC->BindAction(Config->Jump, ETriggerEvent::Completed, this, &ADriftwakeCharacter::StopJump);
		EIC->BindAction(Config->Sprint, ETriggerEvent::Started, this, &ADriftwakeCharacter::StartSprint);
		EIC->BindAction(Config->Sprint, ETriggerEvent::Completed, this, &ADriftwakeCharacter::StopSprint);
		EIC->BindAction(Config->Crouch, ETriggerEvent::Started, this, &ADriftwakeCharacter::ToggleCrouch);
		EIC->BindAction(Config->ADS, ETriggerEvent::Started, this, &ADriftwakeCharacter::StartADS);
		EIC->BindAction(Config->ADS, ETriggerEvent::Completed, this, &ADriftwakeCharacter::StopADS);
		EIC->BindAction(Config->TogglePerspective, ETriggerEvent::Started, this, &ADriftwakeCharacter::TogglePerspective);
		EIC->BindAction(Config->SwapShoulder, ETriggerEvent::Started, this, &ADriftwakeCharacter::SwapShoulder);
		EIC->BindAction(Config->Interact, ETriggerEvent::Started, this, &ADriftwakeCharacter::Interact);
		EIC->BindAction(Config->Fire, ETriggerEvent::Started, this, &ADriftwakeCharacter::Fire);
		EIC->BindAction(Config->Hotbar1, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 0);
		EIC->BindAction(Config->Hotbar2, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 1);
		EIC->BindAction(Config->Hotbar3, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 2);
		EIC->BindAction(Config->Hotbar4, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 3);
		EIC->BindAction(Config->Hotbar5, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 4);
		EIC->BindAction(Config->Hotbar6, ETriggerEvent::Started, this, &ADriftwakeCharacter::SelectHotbar, 5);
	}
}

bool ADriftwakeCharacter::CanJumpInternal_Implementation() const
{
	if (CoyoteTimeRemaining > 0.f && JumpCurrentCount == 0)
	{
		if (const UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			if (Move->IsJumpAllowed() && Move->IsFalling())
			{
				return true;
			}
		}
	}
	return Super::CanJumpInternal_Implementation();
}

void ADriftwakeCharacter::Move(const FInputActionValue& Value)
{
	if (bDead)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Controller)
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
		AddMovementInput(Forward, Axis.Y);
		AddMovementInput(Right, Axis.X);
	}
}

void ADriftwakeCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ADriftwakeCharacter::StartJump()
{
	if (bDead)
	{
		return;
	}
	JumpBufferRemaining = JumpBufferSeconds;
	TryCommitJump();
}

void ADriftwakeCharacter::TryCommitJump()
{
	if (bDead)
	{
		return;
	}

	if (VaultComponent && VaultComponent->TryVault())
	{
		bVaulting = true;
		JumpBufferRemaining = 0.f;
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Vault, GetActorLocation());
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::Dust, GetActorLocation(), GetActorRotation());
		return;
	}

	const bool bCanCoyote = CoyoteTimeRemaining > 0.f;
	const bool bOnGround = GetCharacterMovement() && GetCharacterMovement()->IsMovingOnGround();
	if (bOnGround || bCanCoyote)
	{
		Jump();
		JumpBufferRemaining = 0.f;
		CoyoteTimeRemaining = 0.f;
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Jump, GetActorLocation());
	}
}

void ADriftwakeCharacter::UpdateJumpFeel(float DeltaSeconds)
{
	const bool bInAir = GetCharacterMovement() && GetCharacterMovement()->IsFalling();
	if (bWasInAir && !bInAir)
	{
		NotifyLandedFeel();
	}
	if (!bInAir)
	{
		CoyoteTimeRemaining = CoyoteTimeSeconds;
	}
	else
	{
		CoyoteTimeRemaining = FMath::Max(0.f, CoyoteTimeRemaining - DeltaSeconds);
	}
	bWasInAir = bInAir;

	if (JumpBufferRemaining > 0.f)
	{
		JumpBufferRemaining -= DeltaSeconds;
		if (JumpBufferRemaining > 0.f)
		{
			TryCommitJump();
		}
	}
}

void ADriftwakeCharacter::NotifyLandedFeel()
{
	UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Land, GetActorLocation());
	UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::Dust, GetActorLocation(), FRotator::ZeroRotator);
	PlayLocalRumble(0.18f, 0.08f);
}

void ADriftwakeCharacter::NotifyHitReact(float Damage)
{
	bHitReact = true;
	HitReactRemaining = 0.22f;
	bool bKill = false;
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (const UDriftwakeAttributeSet* Attr = ASC->GetSet<UDriftwakeAttributeSet>())
		{
			bKill = Attr->GetHealth() <= 0.f;
		}
	}
	HitStopRemaining = bKill ? DriftwakeConstants::HitStopKillSeconds : DriftwakeConstants::HitStopHitSeconds;
	CustomTimeDilation = 0.08f;

	if (HasAuthority())
	{
		ClientPlayHitFeel(Damage);
		MulticastPlayWorldFeel(static_cast<uint8>(EDriftwakeAudioEvent::Hit), static_cast<uint8>(EDriftwakeFX::Sparks), GetActorLocation());
	}
	else if (IsLocallyControlled())
	{
		ClientPlayHitFeel_Implementation(Damage);
	}
}

void ADriftwakeCharacter::ClientPlayHitFeel_Implementation(float Damage)
{
	if (CameraShake)
	{
		CameraShake->Start(Damage / 18.f);
	}
	PlayLocalRumble(FMath::Clamp(Damage / 30.f, 0.2f, 0.8f), 0.12f);
}

void ADriftwakeCharacter::ClientPlayFireFeel_Implementation()
{
	if (CameraShake)
	{
		CameraShake->Start(1.f);
	}
	PlayLocalRumble(0.28f, 0.06f);
}

void ADriftwakeCharacter::MulticastPlayWorldFeel_Implementation(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location)
{
	UDriftwakeAudioLibrary::PlayEvent(this, static_cast<EDriftwakeAudioEvent>(AudioEvent), Location);
	UDriftwakeFXLibrary::SpawnFX(this, static_cast<EDriftwakeFX>(FX), Location, GetActorRotation());
}

void ADriftwakeCharacter::UpdateFootsteps(float DeltaSeconds)
{
	if (bDead || !GetCharacterMovement() || !GetCharacterMovement()->IsMovingOnGround())
	{
		FootstepDistance = 0.f;
		return;
	}

	const float Speed = GetVelocity().Size2D();
	if (Speed < 40.f)
	{
		return;
	}

	FootstepDistance += Speed * DeltaSeconds;
	const float Stride = bIsCrouched ? 90.f : (bSprinting ? 180.f : 140.f);
	if (FootstepDistance >= Stride)
	{
		FootstepDistance = 0.f;
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Footstep, GetActorLocation());
	}
}

void ADriftwakeCharacter::ApplyCameraShake(float DeltaSeconds)
{
	if (!CameraShake || !IsLocallyControlled())
	{
		return;
	}
	const FRotator Kick = CameraShake->TickShake(DeltaSeconds);
	if (!Kick.IsNearlyZero())
	{
		AddControllerPitchInput(Kick.Pitch);
		AddControllerYawInput(Kick.Yaw);
	}
}

void ADriftwakeCharacter::PlayLocalRumble(float Intensity, float Duration)
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->IsLocalController())
		{
			PC->PlayDynamicForceFeedback(Intensity, Duration, true, true, true, true);
		}
	}
}

void ADriftwakeCharacter::StopJump()
{
	StopJumping();
}

void ADriftwakeCharacter::StartSprint()
{
	bSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void ADriftwakeCharacter::StopSprint()
{
	bSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = bADS ? ADSSpeed : WalkSpeed;
}

void ADriftwakeCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ADriftwakeCharacter::StartADS()
{
	bADS = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = ADSSpeed;
	FollowCamera->SetFieldOfView(DriftwakeConstants::ADSCameraFOV);
	FirstPersonCamera->SetFieldOfView(DriftwakeConstants::ADSCameraFOV);
}

void ADriftwakeCharacter::StopADS()
{
	bADS = false;
	bUseControllerRotationYaw = bFirstPerson;
	GetCharacterMovement()->bOrientRotationToMovement = !bFirstPerson;
	GetCharacterMovement()->MaxWalkSpeed = bSprinting ? SprintSpeed : WalkSpeed;
	FollowCamera->SetFieldOfView(CameraFOV);
	FirstPersonCamera->SetFieldOfView(CameraFOV);
}

void ADriftwakeCharacter::TogglePerspective()
{
	bFirstPerson = !bFirstPerson;
	ApplyCameraMode();
}

void ADriftwakeCharacter::SwapShoulder()
{
	bRightShoulder = !bRightShoulder;
	ApplyCameraMode();
}

void ADriftwakeCharacter::ApplyCameraMode()
{
	FollowCamera->SetActive(!bFirstPerson);
	FirstPersonCamera->SetActive(bFirstPerson);
	CameraBoom->SocketOffset.Y = bRightShoulder ? 55.f : -55.f;
	bUseControllerRotationYaw = bFirstPerson || bADS;
	GetCharacterMovement()->bOrientRotationToMovement = !(bFirstPerson || bADS);
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetOwnerNoSee(bFirstPerson);
	}

	const float TargetFOV = bADS ? DriftwakeConstants::ADSCameraFOV : CameraFOV;
	FollowCamera->SetFieldOfView(TargetFOV);
	FirstPersonCamera->SetFieldOfView(TargetFOV);
}

void ADriftwakeCharacter::SetCameraFOV(float NewFOV)
{
	CameraFOV = FMath::Clamp(NewFOV, DriftwakeConstants::MinCameraFOV, DriftwakeConstants::MaxCameraFOV);
	ApplyCameraMode();
}

void ADriftwakeCharacter::SetHeadBob(EDriftwakeHeadBob NewHeadBob)
{
	HeadBob = NewHeadBob;
	if (HeadBob == EDriftwakeHeadBob::None)
	{
		HeadBobOffset = FVector::ZeroVector;
		ApplyHeadBob(0.f);
	}
}

void ADriftwakeCharacter::ApplyHeadBob(float DeltaSeconds)
{
	if (!FollowCamera || !FirstPersonCamera)
	{
		return;
	}

	float Amplitude = 0.f;
	float Frequency = 0.f;
	switch (HeadBob)
	{
	case EDriftwakeHeadBob::Low:
		Amplitude = 1.15f;
		Frequency = 7.5f;
		break;
	case EDriftwakeHeadBob::Full:
		Amplitude = 2.8f;
		Frequency = 10.f;
		break;
	case EDriftwakeHeadBob::None:
	default:
		Amplitude = 0.f;
		break;
	}

	const float Speed = GetVelocity().Size2D();
	if (Amplitude > 0.f && Speed > 20.f && !bDead)
	{
		HeadBobTime += DeltaSeconds * Frequency * FMath::Clamp(Speed / WalkSpeed, 0.6f, 1.6f);
		HeadBobOffset.Z = FMath::Sin(HeadBobTime) * Amplitude;
		HeadBobOffset.Y = FMath::Cos(HeadBobTime * 0.5f) * Amplitude * 0.35f;
	}
	else
	{
		HeadBobOffset = FMath::VInterpTo(HeadBobOffset, FVector::ZeroVector, DeltaSeconds, 8.f);
	}

	const FVector Shoulder(0.f, bRightShoulder ? 55.f : -55.f, 60.f);
	CameraBoom->SocketOffset = Shoulder + HeadBobOffset;
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f) + HeadBobOffset);
}

void ADriftwakeCharacter::Interact()
{
	ServerInteract();
}

void ADriftwakeCharacter::ServerInteract_Implementation()
{
	if (bDead)
	{
		return;
	}

	FVector Start;
	FRotator Rot;
	GetActorEyesViewPoint(Start, Rot);
	const FVector End = Start + Rot.Vector() * 280.f;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeInteract), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AActor* Actor = Hit.GetActor())
		{
			if (ADriftwakeShipPawn* Ship = Cast<ADriftwakeShipPawn>(Actor))
			{
				Ship->TryEnter(this);
				return;
			}
			if (AHomesteadPlot* Plot = Cast<AHomesteadPlot>(Actor))
			{
				Plot->BeginClaim(this);
				return;
			}
			if (IDriftwakeInteractable* Interactable = Cast<IDriftwakeInteractable>(Actor))
			{
				if (Interactable->CanInteract(this))
				{
					Interactable->Interact(this);
				}
			}
		}
	}
}

void ADriftwakeCharacter::Fire()
{
	if (bDead)
	{
		return;
	}
	FireAnticipationRemaining = FireAnticipationSeconds;
}

void ADriftwakeCharacter::ServerFire_Implementation()
{
	if (bDead)
	{
		return;
	}

	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return;
	}

	UInventoryComponent* Inv = GetInventory();
	const FName Held = Inv ? Inv->GetVisibleHeldItemId() : NAME_None;

	float ShotDamage = DriftwakeConstants::PunchDamage;
	float ShotRange = DriftwakeConstants::PunchReach;
	float Cooldown = DriftwakeConstants::PunchCooldown;
	bool bGun = false;

	if (!Held.IsNone())
	{
		if (UDriftwakeGameInstance* GI = GetGameInstance<UDriftwakeGameInstance>())
		{
			if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
			{
				if (const FDriftwakeItemRow* Row = Catalog->FindItem(Held))
				{
					if (Row->Category == EDriftwakeItemCategory::Weapon)
					{
						ShotDamage = Row->Damage;
						ShotRange = 12000.f;
						Cooldown = 0.18f;
						bGun = true;
					}
				}
			}
		}
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastFireTime < Cooldown)
	{
		return;
	}
	LastFireTime = Now;

	MulticastPlayWorldFeel(static_cast<uint8>(bGun ? EDriftwakeAudioEvent::Fire : EDriftwakeAudioEvent::Hit), static_cast<uint8>(bGun ? EDriftwakeFX::Muzzle : EDriftwakeFX::Sparks), GetActorLocation() + GetActorForwardVector() * 80.f);
	ClientPlayFireFeel();

	FVector Start;
	FRotator Rot;
	GetActorEyesViewPoint(Start, Rot);
	const FVector End = Start + Rot.Vector() * ShotRange;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeFire), true, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AActor* Target = Hit.GetActor())
		{
			const EDriftwakeHitZone Zone = UDriftwakeCombatLibrary::HitZoneFromBone(Hit.BoneName);
			if (ADestructibleProp* Prop = Cast<ADestructibleProp>(Target))
			{
				Prop->TakeDamage(ShotDamage, FDamageEvent(), GetController(), this);
			}

			const float Dealt = UDriftwakeCombatLibrary::ApplyZonedDamage(Target, ShotDamage, Zone, this);
			if (Dealt > 0.f)
			{
				if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController()))
				{
					bool bKill = false;
					if (UAbilitySystemComponent* ASC = UDriftwakeCombatLibrary::GetASC(Target))
					{
						if (const UDriftwakeAttributeSet* Attr = ASC->GetSet<UDriftwakeAttributeSet>())
						{
							bKill = Attr->GetHealth() <= 0.f;
						}
					}
					PC->ShowHitmarker(bKill);
					if (bKill)
					{
						if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
						{
							Respawn->NotifyKill(PC);
						}
					}
				}
			}
		}
	}
}

void ADriftwakeCharacter::SelectHotbar(const FInputActionValue& Value, int32 Index)
{
	(void)Value;
	ServerSelectHotbar(Index);
}

void ADriftwakeCharacter::ServerSelectHotbar_Implementation(int32 Index)
{
	if (UInventoryComponent* Inv = GetInventory())
	{
		Inv->SetActiveHotbarIndex(Index);
	}
}

float ADriftwakeCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (HasAuthority())
	{
		UDriftwakeCombatLibrary::ApplyZonedDamage(this, DamageAmount, EDriftwakeHitZone::Chest, DamageCauser);
	}
	return Applied;
}

void ADriftwakeCharacter::HandleDeath(AController* Killer)
{
	if (bDead || !HasAuthority())
	{
		return;
	}

	bDead = true;
	GetCharacterMovement()->DisableMovement();

	if (UInventoryComponent* Inv = GetInventory())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADeathLootBag* Bag = GetWorld()->SpawnActor<ADeathLootBag>(ADeathLootBag::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params))
		{
			Bag->SetContents(Inv->DumpAllItems());
		}
		Inv->ClearAll();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
		{
			Respawn->NotifyDied(PC);
		}
	}

	if (Killer)
	{
		if (APlayerController* KillerPC = Cast<APlayerController>(Killer))
		{
			if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
			{
				Respawn->NotifyKill(KillerPC);
			}
		}
	}
}

void ADriftwakeCharacter::ResetForRespawn()
{
	bDead = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		if (UDriftwakeAttributeSet* Attr = PS->GetAttributeSet())
		{
			Attr->ResetToSpawnDefaults();
		}
	}
}

void ADriftwakeCharacter::TryLoadMannequin()
{
	USkeletalMesh* Mannequin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (!Mannequin)
	{
		Mannequin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	}
	if (Mannequin)
	{
		GetMesh()->SetSkeletalMesh(Mannequin);
	}
}
