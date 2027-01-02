// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/SkyburnProtocolCharacter.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Components/InputComponent.h"
#include "Characters/VaultComponent.h"
#include "Core/Interactable.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Combat/SkyburnProtocolWeaponComponent.h"
#include "Combat/SkyburnProtocolHitboxComponent.h"
#include "Combat/Abilities/SkyburnProtocolGA_Fire.h"
#include "Combat/Abilities/SkyburnProtocolGA_Reload.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/HavenCasinoActor.h"
#include "Raids/DeathLootBag.h"
#include "Raids/VaultTerminal.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Raids/RespawnSubsystem.h"
#include "Input/SkyburnProtocolInputConfig.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Components/SphereComponent.h"
#include "Loot/HomesteadPlot.h"
#include "World/DestructibleProp.h"
#include "Characters/Animation/SkyburnProtocolAnimInstance.h"
#include "Characters/Feel/SkyburnProtocolCameraShake.h"
#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "VFX/SkyburnProtocolFXLibrary.h"
#include "MotionWarpingComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "Engine/SkeletalMesh.h"
#include "Characters/SkyburnProtocolPilotMesh.h"
#include "Characters/Animation/SkyburnProtocolCrouchPose.h"
#include "Animation/AnimSequence.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"

ASkyburnProtocolCharacter::ASkyburnProtocolCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	if (CameraBoom) { AddTickPrerequisiteComponent(CameraBoom); }
	bReplicates = true;

	GetCapsuleComponent()->InitCapsuleSize(SkyburnProtocolConstants::CharacterCapsuleRadius, SkyburnProtocolConstants::CharacterCapsuleHalfHeight);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	bUseControllerRotationPitch = false;
	// Camera locked behind the character: mouse X turns the character and camera together.
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	GetCharacterMovement()->JumpZVelocity = SkyburnProtocolConstants::JumpVelocity;
	GetCharacterMovement()->AirControl = 0.23f;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = SkyburnProtocolConstants::CrouchSpeed;
	GetCharacterMovement()->MaxAcceleration = 4680.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2048.f;
	GetCharacterMovement()->GravityScale = 1.f;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(60.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 255.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->SocketOffset = FVector(0.f, 70.f, 55.f);
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
	CameraBoom->CameraLagSpeed = 0.f;
	CameraBoom->CameraRotationLagSpeed = 0.f;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.f;
	CameraBoom->ProbeChannel = ECC_Camera;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(SkyburnProtocolConstants::DefaultCameraFOV);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetActive(false);
	FirstPersonCamera->SetFieldOfView(SkyburnProtocolConstants::DefaultCameraFOV);

	CameraFOV = SkyburnProtocolConstants::DefaultCameraFOV;
	HeadBob = ESkyburnProtocolHeadBob::None;

	VaultComponent = CreateDefaultSubobject<UVaultComponent>(TEXT("VaultComponent"));
	MotionWarping = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));
	WeaponComponent = CreateDefaultSubobject<USkyburnProtocolWeaponComponent>(TEXT("WeaponComponent"));
	HitboxComponent = CreateDefaultSubobject<USkyburnProtocolHitboxComponent>(TEXT("HitboxComponent"));

	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
}

void ASkyburnProtocolCharacter::UpdateLocomotionClip()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || bDead)
	{
		return;
	}

	const float Speed2D = GetVelocity().Size2D();
	// Scale the locomotion play rate by real ground speed so feet plant in every direction.
	if (!bIsCrouched)
	{
		static TMap<FName, float> AuthoredSpeeds;
		const FVector LocalVel = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
		const bool bJog = bSprinting && IsSprintForward();
		const TCHAR* Gait = bJog ? TEXT("Jog") : TEXT("Walk");
		FString Dir = TEXT("Fwd");
		if (FMath::Abs(LocalVel.X) >= FMath::Abs(LocalVel.Y))
		{
			Dir = LocalVel.X < 0.f ? TEXT("Bwd") : TEXT("Fwd");
		}
		else
		{
			Dir = LocalVel.Y < 0.f ? TEXT("Left") : TEXT("Right");
		}
		const FString ClipName = FString::Printf(TEXT("MF_Unarmed_%s_%s"), Gait, *Dir);
		float* Cached = AuthoredSpeeds.Find(FName(*ClipName));
		float Authored = Cached ? *Cached : -1.f;
		if (Authored < 0.f)
		{
			const FString GaitFolder = bJog ? TEXT("Jog") : TEXT("Walk");
			const FString Path = FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/%s/%s.%s"), *GaitFolder, *ClipName, *ClipName);
			UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			Authored = bJog ? 500.f : 200.f;
			if (Seq && Seq->GetPlayLength() > KINDA_SMALL_NUMBER)
			{
				const float Dist = Seq->ExtractRootMotionFromRange(0.0, Seq->GetPlayLength(), FAnimExtractContext()).GetTranslation().Size2D();
				if (Dist / Seq->GetPlayLength() > 20.f)
				{
					Authored = Dist / Seq->GetPlayLength();
				}
			}
			AuthoredSpeeds.Add(FName(*ClipName), Authored);
			UE_LOG(LogTemp, Log, TEXT("LOCO clip=%s authored=%.0f loaded=%d"), *ClipName, Authored, Seq ? 1 : 0);
		}
		const float TargetRate = Speed2D > 40.f ? FMath::Clamp(Speed2D / FMath::Max(Authored, 1.f), 0.5f, 2.2f) : 1.f;
		MeshComp->GlobalAnimRateScale = FMath::FInterpTo(MeshComp->GlobalAnimRateScale, TargetRate, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f, 8.f);
	}
	else
	{
		MeshComp->GlobalAnimRateScale = 1.f;
	}
	const int32 State = Speed2D > 700.f ? 2 : (Speed2D > 40.f ? 1 : 0);
	static int32 LastState = -1;
	if (State != LastState)
	{
		LastState = State;
		const TCHAR* Token = State == 2 ? TEXT("Run") : (State == 1 ? TEXT("Walk") : TEXT("Idle"));
		UE_LOG(LogTemp, Log, TEXT("ANIM playing=%s speed=%.0f mode=%d"), Token, Speed2D, static_cast<int32>(MeshComp->GetAnimationMode()));
	}
}

void ASkyburnProtocolCharacter::CaptureManualCameraSettings()
{
	if (!bUseManualCameraSettings || bManualCameraCaptured || !CameraBoom || !FollowCamera)
	{
		return;
	}
	bManualCameraCaptured = true;
	ManualShoulderOffset = CameraBoom->SocketOffset;
	ManualCameraRotation = FollowCamera->GetRelativeRotation();
	CameraFOV = FollowCamera->FieldOfView;
}

void ASkyburnProtocolCharacter::BeginPlay()
{
	Super::BeginPlay();
	CaptureManualCameraSettings();
	TryLoadMannequin();
	SkyburnProtocolHideExtraMeshes(this);
	UAnimSequence* FoundCrouchIdle = CrouchIdleClip;
	UAnimSequence* FoundCrouchWalk = CrouchWalkClip;
	SkyburnProtocolCrouchPose::SearchCrouchSequences(FoundCrouchIdle, FoundCrouchWalk);
	CrouchIdleClip = FoundCrouchIdle;
	CrouchWalkClip = FoundCrouchWalk;
	BindCrouchPose();
	ApplyCameraMode();
	if (USkyburnProtocolGameInstance* GI = Cast<USkyburnProtocolGameInstance>(GetGameInstance()))
	{
		HeadBob = static_cast<ESkyburnProtocolHeadBob>(FMath::Clamp(GI->SavedHeadBob, 0, 2));
		if (!GI->bCameraFOV110Applied)
		{
			GI->SavedCameraFOV = 110.f;
			GI->bCameraFOV110Applied = true;
			GI->SaveConfig();
		}
		CameraFOV = FMath::Clamp(GI->SavedCameraFOV, SkyburnProtocolConstants::MinCameraFOV, SkyburnProtocolConstants::MaxCameraFOV);
		if (bUseManualCameraSettings && FollowCamera)
		{
			// Manual camera: the FOV set on the FollowCamera component wins over the saved setting.
			CameraFOV = FollowCamera->FieldOfView;
		}
		CameraPreset = GI->SavedCameraPreset == 0 ? 0 : 1;
		// Released game: framing is fixed to the xQc preset; only dev builds may use the classic preset.
		if (!GI->bShowDevCameraOptions) { CameraPreset = 1; }
		ApplyCameraMode();
		UE_LOG(LogTemp, Log, TEXT("CAMSETTINGS loaded headbob=%d fov=%.0f lag=%d rotlag=%d"), GI->SavedHeadBob, CameraFOV, CameraBoom && CameraBoom->bEnableCameraLag ? 1 : 0, CameraBoom && CameraBoom->bEnableCameraRotationLag ? 1 : 0);
	}
	InitAbilityActor();
	CameraShake = NewObject<USkyburnProtocolCameraShake>(this, TEXT("CameraShake"));
}

void ASkyburnProtocolCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetWorld() && !GetAttachParentActor())
	{
		const FString MapName = GetWorld()->GetMapName();
		const bool bSafetyMap = MapName.Contains(TEXT("Homestead")) || MapName.Contains(TEXT("Ashwake")) || MapName.Contains(TEXT("Haven"));
		if (bSafetyMap)
		{
			FVector Loc = GetActorLocation();
			const bool bBlockEdge = MapName.Contains(TEXT("Homestead")) || MapName.Contains(TEXT("Haven"));
			if (bBlockEdge)
			{
				const float Limit = 98000.f;
				const float CX = FMath::Clamp(Loc.X, -Limit, Limit);
				const float CY = FMath::Clamp(Loc.Y, -Limit, Limit);
				if (!FMath::IsNearlyEqual(CX, Loc.X, 1.f) || !FMath::IsNearlyEqual(CY, Loc.Y, 1.f))
				{
					Loc.X = CX;
					Loc.Y = CY;
					SetActorLocation(Loc, false);
					UE_LOG(LogTemp, Warning, TEXT("CHARSAFETY edge clamp %s"), *Loc.ToCompactString());
				}
			}
			bool bUnderTerrain = false;
			FHitResult GroundHit;
			FCollisionQueryParams SafetyParams(SCENE_QUERY_STAT(SkyburnCharFallSafety), true, this);
			const FVector TraceStart(Loc.X, Loc.Y, FMath::Max(Loc.Z + 5000.f, 80000.f));
			const FVector TraceEnd(Loc.X, Loc.Y, -200000.f);
			if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_WorldStatic, SafetyParams) && GroundHit.GetActor())
			{
				const FString HitClass = GroundHit.GetActor()->GetClass()->GetName();
				if (HitClass.Contains(TEXT("Landscape")) && Loc.Z < GroundHit.ImpactPoint.Z - 250.f)
				{
					bUnderTerrain = true;
					FVector Fix = Loc;
					Fix.Z = GroundHit.ImpactPoint.Z + 120.f;
					SetActorLocation(Fix, false);
					if (UCharacterMovementComponent* Move = GetCharacterMovement())
					{
						Move->StopMovementImmediately();
						Move->SetMovementMode(MOVE_Walking);
					}
				bTrackingFall = false;
				LastFallSpeed = 0.f;
					UE_LOG(LogTemp, Warning, TEXT("CHARSAFETY under terrain %.1f ground %.1f"), Loc.Z, GroundHit.ImpactPoint.Z);
				}
			}
			if (!bUnderTerrain && Loc.Z < -4000.f)
			{
				FVector Dest = FVector(-750.f, -300.f, 400.f);
				for (TActorIterator<AActor> It(GetWorld()); It; ++It)
				{
					AActor* Actor = *It;
					if (Actor && Actor->GetActorNameOrLabel().Contains(TEXT("PlayerStart")))
					{
						Dest = Actor->GetActorLocation() + FVector(0.f, 0.f, 40.f);
						break;
					}
				}
				SetActorLocation(Dest, false);
				if (UCharacterMovementComponent* Move = GetCharacterMovement())
				{
					Move->StopMovementImmediately();
					Move->SetMovementMode(MOVE_Walking);
				}
				bTrackingFall = false;
				LastFallSpeed = 0.f;
				UE_LOG(LogTemp, Warning, TEXT("CHARSAFETY respawn from %.1f to %s"), Loc.Z, *Dest.ToCompactString());
			}
		}
	}

	// Local casino exposure volumes are not present during play, so apply the casino mood
	// exposure on the follow camera only while the pawn is inside the casino hall.
	if (FollowCamera)
	{
		const FVector L = GetActorLocation();
		const bool bInCasino = L.X > -27400.f && L.X < -22600.f && L.Y > 4150.f && L.Y < 7450.f && L.Z > 350.f && L.Z < 1200.f;
		FollowCamera->PostProcessSettings.bOverride_AutoExposureBias = bInCasino;
		// +25% exposure only inside the casino; preserve the previous value outside it.
		FollowCamera->PostProcessSettings.AutoExposureBias = bInCasino ? -0.1781f : -0.5f;
		FollowCamera->PostProcessBlendWeight = 1.f;
	}
	ApplyHeadBob(DeltaSeconds);
	UpdateJumpFeel(DeltaSeconds);
	ApplyCameraShake(DeltaSeconds);
	UpdateFootsteps(DeltaSeconds);
	UpdateMoveSpeed();
	UpdateLocomotionClip();
	TickCrouchPose(DeltaSeconds);
	TickPlateUse(DeltaSeconds);
	TickFreeLook(DeltaSeconds);
	ClampOnFootPitch();
	UpdateOnFootCamera(DeltaSeconds);
	{
		static float CamDbgAccum = 0.f;
		CamDbgAccum += DeltaSeconds;
		if (CamDbgAccum > 0.5f && IsLocallyControlled())
		{
			CamDbgAccum = 0.f;
			const FRotator CR = GetController() ? GetController()->GetControlRotation() : FRotator::ZeroRotator;
			const FRotator CamR = FollowCamera ? FollowCamera->GetComponentRotation() : FRotator::ZeroRotator;
			const FVector CamL = FollowCamera ? FollowCamera->GetComponentLocation() : FVector::ZeroVector;
			UE_LOG(LogTemp, Log, TEXT("CAMDBG freelook=%d ctrl=(p%.1f y%.1f r%.1f) cam=(p%.1f y%.1f r%.1f) camloc=(%.0f,%.0f,%.0f) actor=(%.0f,%.0f,%.0f) arm=%.0f"), bFreeLook?1:0, CR.Pitch, CR.Yaw, CR.Roll, CamR.Pitch, CamR.Yaw, CamR.Roll, CamL.X, CamL.Y, CamL.Z, GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z, CameraBoom?CameraBoom->TargetArmLength:0.f);
		}
	}
	UpdateInteractPrompt();
	TickShipEnterHold(DeltaSeconds);
	TrySprintVault();
	TickVitals(DeltaSeconds);

	if (GetAttachParentActor() || bDead)
	{
		bTrackingFall = false;
	}
	else if (GetCharacterMovement() && GetCharacterMovement()->IsFalling())
	{
		if (!bTrackingFall)
		{
			bTrackingFall = true;
			FallPeakZ = GetActorLocation().Z;
		}
		FallPeakZ = FMath::Max(FallPeakZ, static_cast<float>(GetActorLocation().Z));
	}

	if (bDead)
	{
		UpdateDeathVisual(DeltaSeconds);
	}

	if (GetCharacterMovement() && GetCharacterMovement()->IsFalling())
	{
		LastFallSpeed = FMath::Max(LastFallSpeed, -GetVelocity().Z);
		GetCharacterMovement()->MaxAcceleration = 1080.f;
	}
	else if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxAcceleration = 4680.f;
	}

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
			if (const USkyburnProtocolAttributeSet* Attr = ASC->GetSet<USkyburnProtocolAttributeSet>())
			{
				if (Attr->GetHealth() <= 0.f)
				{
					HandleDeath(nullptr);
				}
			}
		}
	}
}

void ASkyburnProtocolCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bDead);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bFirstPerson);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bRightShoulder);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bADS);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bSprinting);
	DOREPLIFETIME(ASkyburnProtocolCharacter, BodyPresentation);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bVaulting);
	DOREPLIFETIME(ASkyburnProtocolCharacter, bHitReact);
	DOREPLIFETIME(ASkyburnProtocolCharacter, PlateUseProgress);
}

UAbilitySystemComponent* ASkyburnProtocolCharacter::GetAbilitySystemComponent() const
{
	if (const ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		return PS->GetAbilitySystemComponent();
	}
	return nullptr;
}

UInventoryComponent* ASkyburnProtocolCharacter::GetInventory() const
{
	if (const ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		return PS->GetInventory();
	}
	return nullptr;
}

FName ASkyburnProtocolCharacter::GetVisibleHeldItemId() const
{
	if (UInventoryComponent* Inv = GetInventory())
	{
		return Inv->GetVisibleHeldItemId();
	}
	return NAME_None;
}

void ASkyburnProtocolCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitAbilityActor();
}

void ASkyburnProtocolCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitAbilityActor();
}

void ASkyburnProtocolCharacter::InitAbilityActor()
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		BodyPresentation = PS->GetBodyPresentation();
		if (UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent())
		{
			ASC->InitAbilityActorInfo(PS, this);
			if (HasAuthority())
			{
				if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
				{
					if (Attr->GetMaxHealth() <= 0.f)
					{
						Attr->ResetToSpawnDefaults();
					}
				}
				GrantCombatAbilities();
				PS->RefreshArmorFromInventory();
			}
		}
	}
}

void ASkyburnProtocolCharacter::GrantCombatAbilities()
{
	if (bAbilitiesGranted || !HasAuthority())
	{
		return;
	}
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->GiveAbility(FGameplayAbilitySpec(USkyburnProtocolGA_Fire::StaticClass(), 1, INDEX_NONE, this));
		ASC->GiveAbility(FGameplayAbilitySpec(USkyburnProtocolGA_Reload::StaticClass(), 1, INDEX_NONE, this));
		bAbilitiesGranted = true;
	}
}

void ASkyburnProtocolCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BindInput(PlayerInputComponent);
}

void ASkyburnProtocolCharacter::BindInput(UInputComponent* PlayerInputComponent)
{
	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	USkyburnProtocolInputConfig* Config = PC->GetInputConfig();
	if (!Config)
	{
		return;
	}
	Config->EnsureReady(PC);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(Config->Move, ETriggerEvent::Triggered, this, &ASkyburnProtocolCharacter::Move);
		EIC->BindAction(Config->Look, ETriggerEvent::Triggered, this, &ASkyburnProtocolCharacter::Look);
		EIC->BindAction(Config->Jump, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::StartJump);
		EIC->BindAction(Config->Jump, ETriggerEvent::Completed, this, &ASkyburnProtocolCharacter::StopJump);
		EIC->BindAction(Config->Sprint, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::StartSprint);
		EIC->BindAction(Config->Sprint, ETriggerEvent::Completed, this, &ASkyburnProtocolCharacter::StopSprint);
		EIC->BindAction(Config->Crouch, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::ToggleCrouch);
		EIC->BindAction(Config->ADS, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::StartADS);
		EIC->BindAction(Config->ADS, ETriggerEvent::Completed, this, &ASkyburnProtocolCharacter::StopADS);
		PlayerInputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &ASkyburnProtocolCharacter::StartAltFreeLook);
		PlayerInputComponent->BindKey(EKeys::LeftAlt, IE_Released, this, &ASkyburnProtocolCharacter::StopAltFreeLook);
		PlayerInputComponent->BindKey(EKeys::RightAlt, IE_Pressed, this, &ASkyburnProtocolCharacter::StartAltFreeLook);
		PlayerInputComponent->BindKey(EKeys::RightAlt, IE_Released, this, &ASkyburnProtocolCharacter::StopAltFreeLook);
		EIC->BindAction(Config->TogglePerspective, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::TogglePerspective);
		EIC->BindAction(Config->SwapShoulder, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SwapShoulder);
		EIC->BindAction(Config->Interact, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::Interact);
		EIC->BindAction(Config->Interact, ETriggerEvent::Completed, this, &ASkyburnProtocolCharacter::StopInteract);
		EIC->BindAction(Config->Fire, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::Fire);
		EIC->BindAction(Config->Reload, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::Reload);
		EIC->BindAction(Config->HotbarScroll, ETriggerEvent::Triggered, this, &ASkyburnProtocolCharacter::CycleHotbar);
		EIC->BindAction(Config->Hotbar1, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 0);
		EIC->BindAction(Config->Hotbar2, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 1);
		EIC->BindAction(Config->Hotbar3, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 2);
		EIC->BindAction(Config->Hotbar4, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 3);
		EIC->BindAction(Config->Hotbar5, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 4);
		EIC->BindAction(Config->Hotbar6, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::SelectHotbar, 5);
		if (Config->UsePlate)
		{
			EIC->BindAction(Config->UsePlate, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::StartPlateUse);
		}
		if (Config->Ping)
		{
			EIC->BindAction(Config->Ping, ETriggerEvent::Started, this, &ASkyburnProtocolCharacter::PingCrosshair);
		}
	}
	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ASkyburnProtocolCharacter::StartPlateUse);
		PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &ASkyburnProtocolCharacter::PingCrosshair);
	}
}

bool ASkyburnProtocolCharacter::CanJumpInternal_Implementation() const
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

void ASkyburnProtocolCharacter::Move(const FInputActionValue& Value)
{
	if (bDead)
	{
		return;
	}
	if (const ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		if (PC->IsAnyMenuOpen())
		{
			return;
		}
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Controller)
	{
		// Free look: movement stays relative to the facing locked when free look began.
		const float MoveYaw = (bFreeLook || bFreeLookReturning) ? FreeLookLockedYaw : Controller->GetControlRotation().Yaw;
		const FRotator Yaw(0.f, MoveYaw, 0.f);
		const FVector Forward = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
		AddMovementInput(Forward, Axis.Y);
		AddMovementInput(Right, Axis.X);
	}
}

void ASkyburnProtocolCharacter::ClampOnFootPitch()
{
	if (!Controller)
	{
		return;
	}
	FRotator CR = Controller->GetControlRotation();
	const float Pitch = FRotator::NormalizeAxis(CR.Pitch);
	float MinP = ManualPitchMin;
	float MaxP = ManualPitchMax;
	if (bADS && IsGunDrawn())
	{
		MinP = ManualADSPitchMin;
		MaxP = ManualADSPitchMax;
	}
	if (bFreeLook || bFreeLookReturning)
	{
		MinP = FMath::Max(MinP, FreeLookLockedPitch - FreeLookTiltLimit);
		MaxP = FMath::Min(MaxP, FreeLookLockedPitch + FreeLookTiltLimit);
		if (MinP > MaxP)
		{
			MinP = MaxP = FMath::Clamp(FreeLookLockedPitch, ManualPitchMin, ManualPitchMax);
		}
	}
	const float Clamped = FMath::Clamp(Pitch, MinP, MaxP);
	if (!FMath::IsNearlyEqual(Pitch, Clamped, 0.01f))
	{
		CR.Pitch = Clamped;
		Controller->SetControlRotation(CR);
	}
}

void ASkyburnProtocolCharacter::Look(const FInputActionValue& Value)
{
	if (const ASkyburnProtocolPlayerController* MenuPC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		if (MenuPC->IsAnyMenuOpen())
		{
			return;
		}
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	float Sensitivity = 0.35f;
	if (const ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		Sensitivity = PC->GetMouseSensitivity();
	}
	AddControllerYawInput(Axis.X * Sensitivity);
	if (bFreeLook || bFreeLookReturning)
	{
		// Free look: small tilt only, reduced sensitivity; clamped to +/-15 deg around the start pitch.
		if (bFreeLook)
		{
			// Same sensitivity and speed as normal look (yaw and the small tilt).
			AddControllerPitchInput(Axis.Y * Sensitivity * 0.85f);
		}
	}
	else
	{
		AddControllerPitchInput(Axis.Y * Sensitivity * 0.85f);
	}
	ClampOnFootPitch();
}

void ASkyburnProtocolCharacter::StartJump()
{
	if (bDead)
	{
		return;
	}
	JumpBufferRemaining = JumpBufferSeconds;
	TryCommitJump();
}

void ASkyburnProtocolCharacter::TryCommitJump()
{
	if (bDead)
	{
		return;
	}

	if (VaultComponent && VaultComponent->TryVault())
	{
		bVaulting = true;
		JumpBufferRemaining = 0.f;
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Vault, GetActorLocation());
		USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::Dust, GetActorLocation(), GetActorRotation());
		return;
	}

	const bool bCanCoyote = CoyoteTimeRemaining > 0.f;
	const bool bOnGround = GetCharacterMovement() && GetCharacterMovement()->IsMovingOnGround();
	if (bOnGround || bCanCoyote)
	{
		Jump();
		JumpBufferRemaining = 0.f;
		CoyoteTimeRemaining = 0.f;
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Jump, GetActorLocation());
	}
}

void ASkyburnProtocolCharacter::UpdateJumpFeel(float DeltaSeconds)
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

void ASkyburnProtocolCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move) return;
	if (Move->MovementMode == MOVE_Falling)
	{
		if (PrevMovementMode != MOVE_Falling || !bTrackingFall)
		{
			bTrackingFall = true;
			FallPeakZ = GetActorLocation().Z;
		}
	}
	else if (Move->MovementMode != MOVE_Walking && Move->MovementMode != MOVE_NavWalking)
	{
		bTrackingFall = false;
	}
}

void ASkyburnProtocolCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	const float Drop = bTrackingFall ? FMath::Max(0.f, FallPeakZ - static_cast<float>(GetActorLocation().Z)) : 0.f;
	ApplyFallDamage(Drop);
	bTrackingFall = false;
	LastFallSpeed = 0.f;
}

void ASkyburnProtocolCharacter::ApplyFallDamage(float DropHeight)
{
	if (!HasAuthority() || bDead || !GetWorld() || GetAttachParentActor())
	{
		return;
	}

	const FString Map = GetWorld()->GetMapName();
	const ASkyburnProtocolGameState* GS = GetWorld()->GetGameState<ASkyburnProtocolGameState>();
	if (Map.Contains(TEXT("Haven")))
	{
		UE_LOG(LogTemp, Log, TEXT("FALLDAMAGE map=%s height=%.1f damage=0 safe=1"), *Map, DropHeight);
		return;
	}
	if (!Map.Contains(TEXT("Homestead")) && !Map.Contains(TEXT("Ashwake")) && GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Haven)
	{
		return;
	}

	float Damage = 0.f;
	if (DropHeight >= FallDamageLethalHeight)
	{
		Damage = 100.f;
	}
	else if (DropHeight > FallDamageMinHeight)
	{
		Damage = 100.f * (DropHeight - FallDamageMinHeight) / FMath::Max(1.f, FallDamageLethalHeight - FallDamageMinHeight);
	}

	UE_LOG(LogTemp, Log, TEXT("FALLDAMAGE map=%s height=%.1f damage=%.2f"), *Map, DropHeight, Damage);
	if (Damage <= 0.f)
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (USkyburnProtocolAttributeSet* Attr = const_cast<USkyburnProtocolAttributeSet*>(ASC->GetSet<USkyburnProtocolAttributeSet>()))
		{
			const float Remaining = FMath::Max(0.f, Attr->GetHealth() - Damage);
			Attr->SetHealth(Remaining);
			Attr->LastDamageWorldTime = GetWorld()->GetTimeSeconds();
			if (Remaining <= 0.f)
			{
				HandleDeath(nullptr);
			}
			else
			{
				NotifyHitReact(Damage);
			}
		}
	}
}

void ASkyburnProtocolCharacter::NotifyLandedFeel()
{
	USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Land, GetActorLocation());
	USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::Dust, GetActorLocation(), FRotator::ZeroRotator);
	PlayLocalRumble(0.18f, 0.08f);
}

void ASkyburnProtocolCharacter::NotifyHitReact(float Damage)
{
	bHitReact = true;
	HitReactRemaining = 0.22f;
	bool bKill = false;
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (const USkyburnProtocolAttributeSet* Attr = ASC->GetSet<USkyburnProtocolAttributeSet>())
		{
			bKill = Attr->GetHealth() <= 0.f;
		}
	}
	HitStopRemaining = bKill ? SkyburnProtocolConstants::HitStopKillSeconds : SkyburnProtocolConstants::HitStopHitSeconds;
	CustomTimeDilation = 0.08f;

	if (HasAuthority())
	{
		ClientPlayHitFeel(Damage);
		MulticastPlayWorldFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Hit), static_cast<uint8>(ESkyburnProtocolFX::Sparks), GetActorLocation());
	}
	else if (IsLocallyControlled())
	{
		ClientPlayHitFeel_Implementation(Damage);
	}
}

void ASkyburnProtocolCharacter::ClientPlayHitFeel_Implementation(float Damage)
{
	if (CameraShake)
	{
		CameraShake->Start(Damage / 18.f);
	}
	PlayLocalRumble(FMath::Clamp(Damage / 30.f, 0.2f, 0.8f), 0.12f);
}

void ASkyburnProtocolCharacter::ClientPlayFireFeel_Implementation()
{
	const float Scale = WeaponComponent ? FMath::Max(0.6f, WeaponComponent->GetStats().Damage / 18.f) : 1.f;
	if (CameraShake)
	{
		CameraShake->Start(Scale);
	}
	PlayLocalRumble(0.28f, 0.06f);
}

void ASkyburnProtocolCharacter::ClientApplyRecoil_Implementation(FRotator Recoil)
{
	AddControllerPitchInput(-Recoil.Pitch);
	AddControllerYawInput(Recoil.Yaw);
}

void ASkyburnProtocolCharacter::MulticastPlayWorldFeel_Implementation(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location)
{
	USkyburnProtocolAudioLibrary::PlayEvent(this, static_cast<ESkyburnProtocolAudioEvent>(AudioEvent), Location);
	USkyburnProtocolFXLibrary::SpawnFX(this, static_cast<ESkyburnProtocolFX>(FX), Location, GetActorRotation());
}

void ASkyburnProtocolCharacter::UpdateFootsteps(float DeltaSeconds)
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
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Footstep, GetActorLocation());
	}
}

void ASkyburnProtocolCharacter::ApplyCameraShake(float DeltaSeconds)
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

void ASkyburnProtocolCharacter::PlayLocalRumble(float Intensity, float Duration)
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->IsLocalController())
		{
			PC->PlayDynamicForceFeedback(Intensity, Duration, true, true, true, true);
		}
	}
}

void ASkyburnProtocolCharacter::StopJump()
{
	StopJumping();
}

void ASkyburnProtocolCharacter::StartSprint()
{
	bSprinting = true;
	CancelPlateUse();
	UpdateMoveSpeed();
}

void ASkyburnProtocolCharacter::StopSprint()
{
	bSprinting = false;
	UpdateMoveSpeed();
}

void ASkyburnProtocolCharacter::ToggleCrouch()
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

void ASkyburnProtocolCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	SyncMeshToCapsule();
}

void ASkyburnProtocolCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	SyncMeshToCapsule();
}

void ASkyburnProtocolCharacter::SyncMeshToCapsule()
{
	if (bDead && bDeathVisualActive)
	{
		return;
	}
	if (GetMesh() && GetCapsuleComponent())
	{
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	}
}

bool ASkyburnProtocolCharacter::IsGunDrawn() const
{
	const UInventoryComponent* Inv = GetInventory();
	if (!Inv)
	{
		return false;
	}
	const int32 Active = Inv->GetActiveHotbarIndex();
	if (Active != 0 && Active != 1)
	{
		return false;
	}
	const FSkyburnProtocolItemStack Held = Inv->GetHotbarSlot(Active);
	return Held.IsValid() && Held.ItemId.ToString().StartsWith(TEXT("gun-"));
}

void ASkyburnProtocolCharacter::BeginFreeLook(bool bFromAlt)
{
	if (bFromAlt) { bFreeLookAlt = true; } else { bFreeLookRMB = true; }
	if (bFreeLook)
	{
		return;
	}
	bFreeLook = true;
	bFreeLookReturning = false;
	FreeLookLockedYaw = GetActorRotation().Yaw;
	// Start from exactly the current view: keep the control rotation as it is, only remember it.
	FreeLookLockedPitch = Controller ? FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch) : 0.f;
	FreeLookStartPitch = FreeLookLockedPitch;
	bUseControllerRotationYaw = false;
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bOrientRotationToMovement = false;
	}
	UE_LOG(LogTemp, Log, TEXT("FREELOOK begin source=%s lockedYaw=%.1f"), bFromAlt ? TEXT("Alt") : TEXT("RMB"), FreeLookLockedYaw);
}

void ASkyburnProtocolCharacter::EndFreeLook(bool bFromAlt)
{
	if (bFromAlt) { bFreeLookAlt = false; } else { bFreeLookRMB = false; }
	if (!bFreeLook || bFreeLookAlt || bFreeLookRMB)
	{
		return;
	}
	bFreeLook = false;
	if (Controller)
	{
		bFreeLookReturning = true;
		FreeLookReturnElapsed = 0.f;
		FreeLookReturnStartYaw = Controller->GetControlRotation().Yaw;
		FreeLookReturnStartPitch = FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch);
	}
	else
	{
		ApplyCameraMode();
	}
	UE_LOG(LogTemp, Log, TEXT("FREELOOK end"));
}

void ASkyburnProtocolCharacter::StartAltFreeLook()
{
	BeginFreeLook(true);
}

void ASkyburnProtocolCharacter::StopAltFreeLook()
{
	EndFreeLook(true);
}

void ASkyburnProtocolCharacter::TickFreeLook(float DeltaSeconds)
{
	if (bFreeLook)
	{
		bUseControllerRotationYaw = false;
		if (GetCharacterMovement())
		{
			GetCharacterMovement()->bOrientRotationToMovement = false;
		}
		return;
	}
	if (!bFreeLookReturning || !Controller)
	{
		return;
	}
	FreeLookReturnElapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(FreeLookReturnElapsed / 0.25f, 0.f, 1.f);
	const float TargetYaw = GetActorRotation().Yaw;
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(FreeLookReturnStartYaw, TargetYaw);
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	FRotator Rot = Controller->GetControlRotation();
	Rot.Yaw = FreeLookReturnStartYaw + DeltaYaw * Eased;
	// Ease the small tilt back to the pitch free look started from.
	const float PitchDelta = FMath::FindDeltaAngleDegrees(FreeLookReturnStartPitch, FreeLookStartPitch);
	Rot.Pitch = FreeLookReturnStartPitch + PitchDelta * Eased;
	Controller->SetControlRotation(Rot);
	if (Alpha >= 1.f)
	{
		bFreeLookReturning = false;
		ApplyCameraMode();
		UE_LOG(LogTemp, Log, TEXT("FREELOOK returned yaw=%.1f actor=%.1f"), Rot.Yaw, TargetYaw);
	}
}

void ASkyburnProtocolCharacter::StartADS()
{
	if (!IsGunDrawn())
	{
		BeginFreeLook(false);
		return;
	}
	bADS = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	UpdateMoveSpeed();
	ApplyCameraMode();
}

void ASkyburnProtocolCharacter::StopADS()
{
	if (bFreeLookRMB)
	{
		EndFreeLook(false);
		return;
	}
	bADS = false;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	UpdateMoveSpeed();
	ApplyCameraMode();
}

void ASkyburnProtocolCharacter::TogglePerspective()
{
	// V is only for aiming with a gun: while ADS with a gun drawn it toggles first-person sights.
	// With no weapon drawn, or not aiming, V does nothing. No first-person on foot otherwise.
	if (!bADS || !IsGunDrawn())
	{
		if (bFirstPerson)
		{
			bFirstPerson = false;
			ApplyCameraMode();
		}
		return;
	}
	bFirstPerson = !bFirstPerson;
	ApplyCameraMode();
}

void ASkyburnProtocolCharacter::SwapShoulder()
{
	bRightShoulder = !bRightShoulder;
	ApplyCameraMode();
}

void ASkyburnProtocolCharacter::ApplyCameraMode()
{
	FollowCamera->SetActive(!bFirstPerson);
	FirstPersonCamera->SetActive(bFirstPerson);
	ApplyCameraPreset();
	if (bFreeLook || bFreeLookReturning)
	{
		bUseControllerRotationYaw = false;
		GetCharacterMovement()->bOrientRotationToMovement = false;
	}
	else
	{
		bUseControllerRotationYaw = true;
		GetCharacterMovement()->bOrientRotationToMovement = false;
	}
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetOwnerNoSee(bFirstPerson);
	}

	// ADS stays third-person and only tightens the FOV a bit.
	const float TargetFOV = bADS ? FMath::Max(SkyburnProtocolConstants::MinCameraFOV, CameraFOV - 20.f) : CameraFOV;
	FollowCamera->SetFieldOfView(TargetFOV);
	FirstPersonCamera->SetFieldOfView(TargetFOV);
}

static TAutoConsoleVariable<int32> CVarSkyburnCameraPreset(
	TEXT("Skyburn.CameraPreset"),
	-1,
	TEXT("On-foot camera preset: 1 = close low chase cam, 0 = classic framing, -1 = saved setting."));

FVector ASkyburnProtocolCharacter::GetCameraShoulderOffset() const
{
	if (bUseManualCameraSettings && bManualCameraCaptured)
	{
		FVector Offset = ManualShoulderOffset;
		Offset.Y = bRightShoulder ? FMath::Abs(Offset.Y) : -FMath::Abs(Offset.Y);
		return Offset;
	}
	if (CameraPreset == 0)
	{
		return FVector(0.f, bRightShoulder ? 70.f : -70.f, 55.f - 52.f); // boom pivot raised to the shoulder
	}
	if (bADS)
	{
		return FVector(0.f, 0.f, 66.f - 52.f);
	}
	// Fortnite-style over-the-shoulder framing (Austin 3:28 AM): camera sits outside the right shoulder
	// at about shoulder height, so the character sits left of center and the view looks past the shoulder,
	// not down onto the back. Y 95 at arm 255 is about 20 deg, roughly 14% of screen width at FOV 110.
	return FVector(0.f, bRightShoulder ? 95.f : -95.f, 62.f - 52.f);
}

void ASkyburnProtocolCharacter::ApplyCameraPreset()
{
	const int32 Override = CVarSkyburnCameraPreset.GetValueOnGameThread();
	if (Override == 0 || Override == 1)
	{
		CameraPreset = Override;
	}
	if (!CameraBoom || !FollowCamera)
	{
		return;
	}
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
	CameraBoom->bDoCollisionTest = true;
	if (bUseManualCameraSettings)
	{
		if (bManualCameraCaptured)
		{
			FollowCamera->SetRelativeRotation(ManualCameraRotation);
			CameraBoom->SocketOffset = GetCameraShoulderOffset();
		}
		return;
	}
	if (CameraPreset == 0)
	{
		CameraBoom->TargetArmLength = 200.f;
		FollowCamera->SetRelativeRotation(FRotator::ZeroRotator);
	}
	else
	{
		CameraBoom->TargetArmLength = 255.f;
		// Positive pitch looks up in UE; +6 tilted the view up and dropped the character low in frame.
		// -3 tilts slightly down so the horizon sits just above center, over the shoulder.
		FollowCamera->SetRelativeRotation(FRotator(-3.f, 0.f, 0.f));
	}
	CameraBoom->SocketOffset = GetCameraShoulderOffset();
}

void ASkyburnProtocolCharacter::SetCameraPreset(int32 Preset)
{
	CameraPreset = Preset == 0 ? 0 : 1;
	CVarSkyburnCameraPreset->Set(-1, ECVF_SetByConsole);
	if (USkyburnProtocolGameInstance* GI = Cast<USkyburnProtocolGameInstance>(GetGameInstance()))
	{
		GI->SavedCameraPreset = CameraPreset;
		GI->SaveConfig();
	}
	ApplyCameraMode();
	UE_LOG(LogTemp, Log, TEXT("CAMSETTINGS preset=%d fov=%.0f"), CameraPreset, CameraFOV);
}

void ASkyburnProtocolCharacter::ToggleCameraPreset()
{
	SetCameraPreset(CameraPreset == 0 ? 1 : 0);
}

void ASkyburnProtocolCharacter::SetCameraFOV(float NewFOV)
{
	CameraFOV = FMath::Clamp(NewFOV, SkyburnProtocolConstants::MinCameraFOV, SkyburnProtocolConstants::MaxCameraFOV);
	if (USkyburnProtocolGameInstance* GI = Cast<USkyburnProtocolGameInstance>(GetGameInstance()))
	{
		GI->SavedCameraFOV = CameraFOV;
		GI->SaveConfig();
	}
	ApplyCameraMode();
}

void ASkyburnProtocolCharacter::SetHeadBob(ESkyburnProtocolHeadBob NewHeadBob)
{
	HeadBob = NewHeadBob;
	if (USkyburnProtocolGameInstance* GI = Cast<USkyburnProtocolGameInstance>(GetGameInstance()))
	{
		GI->SavedHeadBob = static_cast<int32>(HeadBob);
		GI->SaveConfig();
	}
	if (HeadBob == ESkyburnProtocolHeadBob::None)
	{
		HeadBobOffset = FVector::ZeroVector;
		ApplyHeadBob(0.f);
	}
}

void ASkyburnProtocolCharacter::ApplyHeadBob(float DeltaSeconds)
{
	if (!FollowCamera || !FirstPersonCamera)
	{
		return;
	}

	float Amplitude = 0.f;
	float Frequency = 0.f;
	switch (HeadBob)
	{
	case ESkyburnProtocolHeadBob::Low:
		Amplitude = 1.15f;
		Frequency = 7.5f;
		break;
	case ESkyburnProtocolHeadBob::Full:
		Amplitude = 2.8f;
		Frequency = 10.f;
		break;
	case ESkyburnProtocolHeadBob::None:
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

	const FVector Shoulder = GetCameraShoulderOffset();
	CameraBoom->SocketOffset = Shoulder + HeadBobOffset;
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f) + HeadBobOffset);
}

void ASkyburnProtocolCharacter::UpdateMoveSpeed()
{
	if (!GetCharacterMovement())
	{
		return;
	}

	float Speed = WalkSpeed;
	if (bIsCrouched)
	{
		Speed = SkyburnProtocolConstants::CrouchSpeed;
		const FVector LocalVel = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
		if (LocalVel.X < -20.f && FMath::Abs(LocalVel.X) >= FMath::Abs(LocalVel.Y))
		{
			Speed = 160.f; // crouch backward is slower so the backward stride can keep up
		}
	}
	else if (bADS)
	{
		Speed = ADSSpeed;
	}
	else if (bSprinting && IsSprintForward())
	{
		Speed = SprintSpeed;
	}

	float Load = 0.f;
	if (UInventoryComponent* Inv = GetInventory())
	{
		Load = static_cast<float>(Inv->GetBackpack().Num());
	}
	const float Carry = FMath::Max(0.92f, 1.f - Load * 0.012f);
	GetCharacterMovement()->MaxWalkSpeed = Speed * Carry;
}

void ASkyburnProtocolCharacter::TrySprintVault()
{
	if (!bSprinting || bVaulting || bDead || !VaultComponent)
	{
		return;
	}
	if (GetCharacterMovement() && GetCharacterMovement()->IsMovingOnGround() && GetVelocity().Size2D() > 500.f)
	{
		if (VaultComponent->TryVault())
		{
			bVaulting = true;
			USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Vault, GetActorLocation());
		}
	}
}

void ASkyburnProtocolCharacter::UpdateInteractPrompt()
{
	CachedInteractPrompt = FText::GetEmpty();
	if (!IsLocallyControlled() || bDead)
	{
		return;
	}

	FVector Start;
	FRotator Rot;
	GetActorEyesViewPoint(Start, Rot);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolPrompt), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Rot.Vector() * 420.f, ECC_Visibility, Params))
	{
		if (AActor* Actor = Hit.GetActor())
		{
			if (ISkyburnProtocolInteractable* Interactable = Cast<ISkyburnProtocolInteractable>(Actor))
			{
				CachedInteractPrompt = Interactable->GetInteractPrompt();
			}
			else if (Cast<ASkyburnProtocolShipPawn>(Actor))
			{
				CachedInteractPrompt = FText::FromString(TEXT("Hold E Enter"));
			}
		}
	}
	if (CachedInteractPrompt.IsEmpty())
	{
		TArray<AActor*> Ships;
		UGameplayStatics::GetAllActorsOfClass(this, ASkyburnProtocolShipPawn::StaticClass(), Ships);
		for (AActor* ShipActor : Ships)
		{
			if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(ShipActor))
			{
				const float Reach = Ship->GetInteractReach();
				if (FVector::Dist(GetActorLocation(), Ship->GetActorLocation()) <= Reach && Ship->CanInteract(this))
				{
					CachedInteractPrompt = Ship->GetInteractPrompt();
					break;
				}
			}
		}
	}
}

void ASkyburnProtocolCharacter::TickVitals(float DeltaSeconds)
{
	if (!HasAuthority() || bDead)
	{
		return;
	}
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->RefreshArmorFromInventory();
	}
}

bool ASkyburnProtocolCharacter::IsNearEnterableShip() const
{
	if (!GetWorld())
	{
		return false;
	}
	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(this, ASkyburnProtocolShipPawn::StaticClass(), Ships);
	for (AActor* ShipActor : Ships)
	{
		if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(ShipActor))
		{
			if (FVector::Dist(GetActorLocation(), Ship->GetActorLocation()) <= Ship->GetInteractReach() && Ship->CanInteract(this))
			{
				return true;
			}
		}
	}
	return false;
}

void ASkyburnProtocolCharacter::TickShipEnterHold(float DeltaSeconds)
{
	if (!bShipEnterPending)
	{
		return;
	}
	if (!bInteractHeld || !IsNearEnterableShip())
	{
		bShipEnterPending = false;
		ShipEnterHoldTime = 0.f;
		return;
	}
	ShipEnterHoldTime += DeltaSeconds;
	if (ShipEnterHoldTime >= 1.f)
	{
		bShipEnterPending = false;
		ShipEnterHoldTime = 0.f;
		UE_LOG(LogTemp, Log, TEXT("SHIPSTATE enter hold complete"));
		ServerInteract();
	}
}

void ASkyburnProtocolCharacter::Interact()
{
	bInteractHeld = true;
	if (IsNearEnterableShip())
	{
		// Entering the ship takes a 1 s hold on E.
		bShipEnterPending = true;
		ShipEnterHoldTime = 0.f;
		return;
	}
	ServerInteract();
}

void ASkyburnProtocolCharacter::StopInteract()
{
	bInteractHeld = false;
	bShipEnterPending = false;
	ShipEnterHoldTime = 0.f;
	ServerStopInteract();
}

void ASkyburnProtocolCharacter::ServerInteract_Implementation()
{
	if (bDead)
	{
		return;
	}

	FVector Start;
	FRotator Rot;
	GetActorEyesViewPoint(Start, Rot);
	const FVector End = Start + Rot.Vector() * 420.f;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolInteract), false, this);
	AActor* Actor = nullptr;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Actor = Hit.GetActor();
	}
	if (!Actor)
	{
		TArray<FHitResult> Overlaps;
		FCollisionShape Sphere = FCollisionShape::MakeSphere(90.f);
		GetWorld()->SweepMultiByChannel(Overlaps, GetActorLocation(), GetActorLocation() + GetActorForwardVector() * 80.f, FQuat::Identity, ECC_Pawn, Sphere, Params);
		for (const FHitResult& Overlap : Overlaps)
		{
			if (Overlap.GetActor() && Overlap.GetActor() != this)
			{
				Actor = Overlap.GetActor();
				break;
			}
		}
	}
	if (!Actor)
	{
		TArray<AActor*> Ships;
		UGameplayStatics::GetAllActorsOfClass(this, ASkyburnProtocolShipPawn::StaticClass(), Ships);
		for (AActor* ShipActor : Ships)
		{
			if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(ShipActor))
			{
				const float Reach = Ship->GetInteractReach();
				if (FVector::Dist(GetActorLocation(), Ship->GetActorLocation()) <= Reach && Ship->CanInteract(this))
				{
					Ship->TryEnter(this);
					return;
				}
			}
		}
		return;
	}

	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController());

	if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(Actor))
	{
		Ship->TryEnter(this);
		return;
	}
	if (AHomesteadPlot* Plot = Cast<AHomesteadPlot>(Actor))
	{
		if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			if (PS->GetHomePlotId() == Plot->GetPlotId() && PS->IsHomeowner())
			{
				if (PC)
				{
					PC->ShowHomeMenu();
				}
				return;
			}
		}
		Plot->BeginClaim(this);
		return;
	}
	if (AHavenCasinoActor* Casino = Cast<AHavenCasinoActor>(Actor))
	{
		if (PC)
		{
			PC->ShowCasinoMenu(Casino->Game);
		}
		return;
	}
	if (ASkyburnProtocolQuestNPC* QuestNPC = Cast<ASkyburnProtocolQuestNPC>(Actor))
	{
		if (PC)
		{
			PC->ShowQuestMenu(QuestNPC->GetNPCId());
		}
		return;
	}
	if (ASkyburnProtocolCosmeticsVendor* Vendor = Cast<ASkyburnProtocolCosmeticsVendor>(Actor))
	{
		if (PC)
		{
			PC->ShowCosmeticsMenu();
		}
		return;
	}
	if (ISkyburnProtocolInteractable* Interactable = Cast<ISkyburnProtocolInteractable>(Actor))
	{
		if (Interactable->CanInteract(this))
		{
			Interactable->Interact(this);
			if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
			{
				PS->RefreshArmorFromInventory();
				if (UInventoryComponent* Inv = PS->GetInventory())
				{
					for (const FSkyburnProtocolItemStack& Stack : Inv->DumpAllItems())
					{
						PS->NotifyQuestItem(Stack.ItemId, Stack.Quantity);
					}
				}
			}
		}
	}
}

void ASkyburnProtocolCharacter::ServerStopInteract_Implementation()
{
	TArray<AActor*> Vaults;
	UGameplayStatics::GetAllActorsOfClass(this, AVaultTerminal::StaticClass(), Vaults);
	for (AActor* Actor : Vaults)
	{
		if (AVaultTerminal* Vault = Cast<AVaultTerminal>(Actor))
		{
			Vault->CancelHack(this);
		}
	}
}

void ASkyburnProtocolCharacter::Fire()
{
	if (bDead)
	{
		return;
	}
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		if (PC->IsAnyMenuOpen())
		{
			return;
		}
	}
	CancelPlateUse();
	if (UInventoryComponent* Inv = GetInventory())
	{
		const FName Held = Inv->GetVisibleHeldItemId();
		if (Held == TEXT("plate") || Held == TEXT("cell"))
		{
			StartPlateUse();
			return;
		}
	}
	FireAnticipationRemaining = FireAnticipationSeconds;
}

void ASkyburnProtocolCharacter::Reload()
{
	if (!bDead)
	{
		ServerReload();
	}
}

void ASkyburnProtocolCharacter::ServerReload_Implementation()
{
	if (bDead)
	{
		return;
	}
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->TryActivateAbilityByClass(USkyburnProtocolGA_Reload::StaticClass());
	}
	else if (WeaponComponent)
	{
		WeaponComponent->TryReload();
	}
}

void ASkyburnProtocolCharacter::ServerFire_Implementation()
{
	if (bDead)
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->TryActivateAbilityByClass(USkyburnProtocolGA_Fire::StaticClass());
	}
	else if (WeaponComponent)
	{
		WeaponComponent->TryFire();
	}

	ClientPlayFireFeel();
	if (WeaponComponent)
	{
		ClientApplyRecoil(WeaponComponent->ConsumeRecoil());
	}
}

void ASkyburnProtocolCharacter::SelectHotbar(const FInputActionValue& Value, int32 Index)
{
	(void)Value;
	ServerSelectHotbar(Index);
}

void ASkyburnProtocolCharacter::CycleHotbar(const FInputActionValue& Value)
{
	const float Axis = Value.Get<float>();
	UInventoryComponent* Inv = GetInventory();
	if (!Inv)
	{
		return;
	}
	const int32 Unlocked = FMath::Max(1, Inv->GetUnlockedHotbarSlots());
	int32 Next = Inv->GetActiveHotbarIndex() + (Axis > 0.f ? -1 : 1);
	if (Next < 0) Next = Unlocked - 1;
	if (Next >= Unlocked) Next = 0;
	ServerSelectHotbar(Next);
}

void ASkyburnProtocolCharacter::ServerSelectHotbar_Implementation(int32 Index)
{
	if (UInventoryComponent* Inv = GetInventory())
	{
		Inv->SetActiveHotbarIndex(Index);
	}
	if (WeaponComponent)
	{
		WeaponComponent->RefreshFromInventory();
	}
}

float ASkyburnProtocolCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (HasAuthority())
	{
		USkyburnProtocolCombatLibrary::ApplyZonedDamage(this, DamageAmount, ESkyburnProtocolHitZone::Chest, DamageCauser);
	}
	return Applied;
}

void ASkyburnProtocolCharacter::HandleDeath(AController* Killer)
{
	if (bDead || !HasAuthority())
	{
		return;
	}

	bDead = true;
	GetCharacterMovement()->DisableMovement();
	bTrackingFall = false;

	// Start covering the view before changing the body or dropping loot.
	if (ASkyburnProtocolPlayerController* DeathPC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		DeathPC->PrepareDeathOverlay();
	}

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
	ApplyDeathVisual();
}

void ASkyburnProtocolCharacter::ApplyDeathVisual()
{
	if (bDeathVisualActive)
	{
		return;
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}
	bDeathVisualActive = true;
	DeathPoseTime = 0.f;
	DeathMeshTransform = MeshComp->GetRelativeTransform();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	UPhysicsAsset* Physics = MeshComp->GetPhysicsAsset();
	if (!Physics && GetNetMode() != NM_DedicatedServer && MeshComp->GetBoneIndex(TEXT("pelvis")) != INDEX_NONE)
	{
		Physics = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin"));
		if (Physics)
		{
			MeshComp->SetPhysicsAsset(Physics, true);
		}
	}
	if (GetNetMode() != NM_DedicatedServer && Physics && Physics->SkeletalBodySetups.Num() > 0)
	{
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		MeshComp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		MeshComp->SetAllBodiesSimulatePhysics(true);
		MeshComp->SetSimulatePhysics(true);
		MeshComp->WakeAllRigidBodies();
		MeshComp->bBlendPhysics = true;
		bDeathRagdoll = MeshComp->IsSimulatingPhysics();
		if (bDeathRagdoll)
		{
			MeshComp->AddImpulse(-GetActorForwardVector() * 90.f + FVector(0.f, 0.f, 20.f), NAME_None, true);
		}
	}
	if (!bDeathRagdoll)
	{
		MeshComp->GlobalAnimRateScale = 0.f;
		MeshComp->bPauseAnims = true;
	}
	UE_LOG(LogTemp, Log, TEXT("DEATHVISUAL ragdoll=%d physics=%d"), bDeathRagdoll ? 1 : 0, Physics ? 1 : 0);
}

void ASkyburnProtocolCharacter::UpdateDeathVisual(float DeltaSeconds)
{
	if (!bDeathVisualActive)
	{
		ApplyDeathVisual();
	}
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || bDeathRagdoll)
	{
		return;
	}
	// Fallback collapse pose for meshes without a usable physics asset.
	DeathPoseTime = FMath::Min(1.f, DeathPoseTime + DeltaSeconds / 0.45f);
	const float A = DeathPoseTime * DeathPoseTime;
	const FQuat Fall(FVector::RightVector, FMath::DegreesToRadians(85.f * A));
	MeshComp->SetRelativeRotation((Fall * DeathMeshTransform.GetRotation()).Rotator());
	MeshComp->SetRelativeLocation(DeathMeshTransform.GetLocation() + FVector(0.f, 0.f, 15.f * A));
}

void ASkyburnProtocolCharacter::ResetForRespawn()
{
	bDead = false;
	bTrackingFall = false;
	LastFallSpeed = 0.f;
	if (bDeathVisualActive && GetMesh())
	{
		const ASkyburnProtocolCharacter* Defaults = GetClass()->GetDefaultObject<ASkyburnProtocolCharacter>();
		USkeletalMeshComponent* MeshComp = GetMesh();
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetAllBodiesSimulatePhysics(false);
		MeshComp->SetPhysicsAsset(nullptr, false);
		MeshComp->bBlendPhysics = false;
		MeshComp->bPauseAnims = false;
		MeshComp->GlobalAnimRateScale = 1.f;
		MeshComp->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		MeshComp->SetRelativeTransform(DeathMeshTransform);
		if (Defaults && Defaults->GetMesh())
		{
			MeshComp->SetCollisionProfileName(Defaults->GetMesh()->GetCollisionProfileName());
			MeshComp->SetCollisionEnabled(Defaults->GetMesh()->GetCollisionEnabled());
		}
		if (Defaults && Defaults->GetCapsuleComponent())
		{
			GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, Defaults->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Pawn));
		}
	}
	bDeathVisualActive = false;
	bDeathRagdoll = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
		{
			Attr->ResetToSpawnDefaults();
		}
	}
}

void ASkyburnProtocolCharacter::RefreshAppearance()
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		BodyPresentation = PS->GetBodyPresentation();
	}
	TryLoadMannequin();
}

void ASkyburnProtocolCharacter::TryLoadMannequin()
{
	if (bDead && bDeathVisualActive)
	{
		return;
	}
	SkyburnProtocolApplyPilotMesh(this, BodyPresentation == 2, FLinearColor(0.30f, 0.34f, 0.26f));
	SyncMeshToCapsule();
	BindCrouchPose();
}

void ASkyburnProtocolCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetMesh() && CrouchPoseHandle.IsValid())
	{
		GetMesh()->UnregisterOnBoneTransformsFinalizedDelegate(CrouchPoseHandle);
		CrouchPoseHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void ASkyburnProtocolCharacter::BindCrouchPose()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}
	if (CrouchPoseHandle.IsValid())
	{
		MeshComp->UnregisterOnBoneTransformsFinalizedDelegate(CrouchPoseHandle);
		CrouchPoseHandle.Reset();
	}
	CrouchPoseHandle = MeshComp->RegisterOnBoneTransformsFinalizedDelegate(
		FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &ASkyburnProtocolCharacter::HandleBonesFinalized));
}

void ASkyburnProtocolCharacter::HandleBonesFinalized()
{
	SkyburnProtocolCrouchPose::Apply(GetMesh(), this, CrouchPoseAlpha, CrouchIdleClip, CrouchWalkClip, CrouchClipTime);
}

void ASkyburnProtocolCharacter::TickCrouchPose(float DeltaSeconds)
{
	const float Target = bIsCrouched ? 1.f : 0.f;
	const float Speed = SkyburnProtocolConstants::CrouchBlendSeconds > KINDA_SMALL_NUMBER
		? (1.f / SkyburnProtocolConstants::CrouchBlendSeconds)
		: 5.f;
	CrouchPoseAlpha = FMath::FInterpConstantTo(CrouchPoseAlpha, Target, DeltaSeconds, Speed);
	// Crouch locomotion play rate follows actual ground speed so the feet plant without sliding.
	// The stride is stretched ~1.45x in the pose, so the authored speed is scaled by the same factor.
	float CrouchRate = 1.f;
	if (bIsCrouched && GetVelocity().Size2D() > 40.f)
	{
		const FVector LocalVel = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
		CrouchRate = SkyburnProtocolCrouchPose::GetCrouchLocomotionPlayRate(LocalVel, CrouchWalkClip);
	}
	CrouchClipTime += DeltaSeconds * CrouchRate;
	SyncMeshToCapsule();
}

bool ASkyburnProtocolCharacter::CanRepairPlate() const
{
	const UInventoryComponent* Inv = GetInventory();
	if (!Inv || Inv->GetVisibleArmorItemId().IsNone())
	{
		return false;
	}
	if (Inv->CountItem(TEXT("plate")) <= 0 && Inv->CountItem(TEXT("cell")) <= 0)
	{
		return false;
	}
	if (const UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (const USkyburnProtocolAttributeSet* Attr = ASC->GetSet<USkyburnProtocolAttributeSet>())
		{
			return Attr->GetShield() < Attr->GetMaxShield() - KINDA_SMALL_NUMBER;
		}
	}
	return false;
}

void ASkyburnProtocolCharacter::StartPlateUse()
{
	if (bDead || bSprinting)
	{
		return;
	}
	ServerStartPlateUse();
}

void ASkyburnProtocolCharacter::CancelPlateUse()
{
	if (bPlateUseActive || PlateUseProgress > 0.f)
	{
		ServerCancelPlateUse();
	}
	bPlateUseActive = false;
	PlateUseProgress = 0.f;
}

void ASkyburnProtocolCharacter::ServerStartPlateUse_Implementation()
{
	if (bDead || bSprinting || !CanRepairPlate())
	{
		return;
	}
	bPlateUseActive = true;
	PlateUseProgress = 0.f;
}

void ASkyburnProtocolCharacter::ServerCancelPlateUse_Implementation()
{
	bPlateUseActive = false;
	PlateUseProgress = 0.f;
}

void ASkyburnProtocolCharacter::TickPlateUse(float DeltaSeconds)
{
	if (!HasAuthority() || !bPlateUseActive)
	{
		return;
	}
	if (bDead || bSprinting || !CanRepairPlate())
	{
		bPlateUseActive = false;
		PlateUseProgress = 0.f;
		return;
	}
	PlateUseProgress = FMath::Clamp(PlateUseProgress + DeltaSeconds / SkyburnProtocolConstants::PlateUseSeconds, 0.f, 1.f);
	if (PlateUseProgress >= 1.f)
	{
		if (UInventoryComponent* Inv = GetInventory())
		{
			Inv->RepairVestWithPlate();
		}
		bPlateUseActive = false;
		PlateUseProgress = 0.f;
	}
}

void ASkyburnProtocolCharacter::PingCrosshair()
{
	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController());
	if (!PC || PC->IsPlanetMapOpen() || PC->IsAnyMenuOpen() || !GetWorld())
	{
		return;
	}

	FVector Start;
	FRotator Rot;
	GetActorEyesViewPoint(Start, Rot);
	if (PC->PlayerCameraManager)
	{
		Start = PC->PlayerCameraManager->GetCameraLocation();
		Rot = PC->PlayerCameraManager->GetCameraRotation();
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolPing), false, this);
	const FVector End = Start + Rot.Vector() * 80000.f;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Hit.Location = End;
	}
	PC->PlaceOrTogglePing(Hit.Location);
}

void ASkyburnProtocolCharacter::ApplyFreeLookBoom()
{
	if (!CameraBoom || !FollowCamera)
	{
		return;
	}
	const bool bWant = (bFreeLook || bFreeLookReturning) && Controller;
	if (bWant)
	{
		// Free look orbits by yaw only, so the camera keeps the same distance and height.
		// Pitch only tilts the view, clamped to -45..+60.
		// Keep the boom driven by the control rotation exactly as in normal look, so entering free look
		// cannot change the view. Only the character stops following the control yaw.
		CameraBoom->bUsePawnControlRotation = true;
		// Small tilt only: pitch may move +/-15 deg around the pitch when free look began.
		FRotator CR = Controller->GetControlRotation();
		const float Pitch = FRotator::NormalizeAxis(CR.Pitch);
		ClampOnFootPitch();
		bFreeLookBoomActive = true;
	}
	else if (bFreeLookBoomActive)
	{
		bFreeLookBoomActive = false;
		CameraBoom->bUsePawnControlRotation = true;
		FollowCamera->SetRelativeRotation((bUseManualCameraSettings && bManualCameraCaptured) ? ManualCameraRotation : FRotator((CameraPreset == 0) ? 0.f : -3.f, 0.f, 0.f));
	}
}

void ASkyburnProtocolCharacter::UpdateOnFootCamera(float DeltaSeconds)
{
	if (!CameraBoom || !FollowCamera || !GetCapsuleComponent())
	{
		return;
	}
	ApplyFreeLookBoom();

	if (bFirstPerson && (!bADS || !IsGunDrawn()))
	{
		bFirstPerson = false;
		ApplyCameraMode();
	}

	// One locked framing: arm length, offsets and FOV do not change with walk, sprint, crouch or backpedal.
	// The engine spring-arm probe is replaced by our own sweep so the player's own body, gear and the
	// ground under the feet never shorten the arm. Only real walls and ceilings pull the camera in.
	CameraBoom->bEnableCameraLag = false;
	CameraBoom->bEnableCameraRotationLag = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->ProbeSize = 12.f;
	CameraBoom->ProbeChannel = ECC_Camera;

	// Pivot at the shoulder. Crouch only lowers this pivot smoothly with the capsule; distance stays the same.
	const float PivotZ = 66.f; // 155 cm above the feet with the standing 89 cm capsule half-height.
	const float CrouchDrop = bIsCrouched ? 0.f : 0.f;
	const float TargetPivotZ = PivotZ - CrouchDrop;
	const float CurPivotZ = CameraBoom->GetRelativeLocation().Z;
	const float NewPivotZ = FMath::FInterpTo(CurPivotZ, TargetPivotZ, DeltaSeconds, 10.f);
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, NewPivotZ));

	const float BaseArm = (bUseManualCameraSettings && bManualCameraCaptured) ? CameraBoom->TargetArmLength : ((CameraPreset == 0) ? 200.f : 255.f);
	UWorld* World = GetWorld();
	const FVector Pivot = CameraBoom->GetComponentLocation();

	// Floors under the feet are ignored so slopes never pull the camera in. A ship hull is NOT a floor:
	// its top is real geometry, so the camera pulls in instead of dropping through it.
	auto IsGroundLike = [this](const FHitResult& Hit)
	{
		if (Hit.ImpactNormal.Z <= 0.65f)
		{
			return false;
		}
		if (Cast<ASkyburnProtocolShipPawn>(Hit.GetActor()))
		{
			return false;
		}
		const float FeetZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		return Hit.ImpactPoint.Z < FeetZ + 20.f;
	};
	auto Ignored = [this](const FHitResult& Hit)
	{
		const AActor* A = Hit.GetActor();
		if (!A || A == this)
		{
			return true;
		}
		if (A->GetOwner() == this || A->GetAttachParentActor() == this)
		{
			return true;
		}
		return false;
	};

	// Enclosed space: a ceiling within 4 m, or a wall within 1.7 m to either side. Ground-like hits ignored.
	bool bEnclosed = false;
	if (World)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnEnclosed), false, this);
		TArray<AActor*> Attached;
		GetAttachedActors(Attached);
		Params.AddIgnoredActors(Attached);
		auto Blocked = [&](const FVector& End)
		{
			TArray<FHitResult> Hits;
			World->LineTraceMultiByChannel(Hits, Pivot, End, ECC_Camera, Params);
			for (const FHitResult& Hit : Hits)
			{
				if (Hit.bBlockingHit && !Ignored(Hit) && !IsGroundLike(Hit))
				{
					return true;
				}
			}
			return false;
		};
		const FVector Right = FRotationMatrix(FRotator(0.f, CameraBoom->GetComponentRotation().Yaw, 0.f)).GetUnitAxis(EAxis::Y);
		bEnclosed = Blocked(Pivot + FVector(0.f, 0.f, 400.f)) || Blocked(Pivot + Right * 170.f) || Blocked(Pivot - Right * 170.f);
	}
	// Enclosed pull-in is no longer applied on its own: framing only changes when the probe hits a real wall or ceiling.
	EnclosedAlpha = 0.f;
	const float DesiredArm = BaseArm;
	CameraBoom->TargetArmLength = DesiredArm;

	// Desired camera position from the boom rotation, fixed arm and shoulder offset.
	const FRotator BoomRot = CameraBoom->GetComponentRotation();
	const FVector Shoulder = GetCameraShoulderOffset();
	const FVector Desired = Pivot - BoomRot.Vector() * DesiredArm + BoomRot.RotateVector(Shoulder);

	float AllowedDist = FVector::Dist(Pivot, Desired);
	if (World)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnCamSweep), false, this);
		TArray<AActor*> Attached;
		GetAttachedActors(Attached);
		Params.AddIgnoredActors(Attached);
		TArray<FHitResult> Hits;
		World->SweepMultiByChannel(Hits, Pivot, Desired, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12.f), Params);
		const float Full = FMath::Max(AllowedDist, 1.f);
		for (const FHitResult& Hit : Hits)
		{
			if (!Hit.bBlockingHit || Ignored(Hit) || IsGroundLike(Hit))
			{
				continue;
			}
			const float HitDist = Hit.bStartPenetrating ? 40.f : FMath::Max(40.f, Hit.Distance);
			AllowedDist = FMath::Min(AllowedDist, HitDist);
		}
	}

	// Smoothed probe distance: pull in fast so the camera never clips, ease out slowly,
	// and hold through brief clear frames (hysteresis) so a doorway edge cannot flicker.
	if (SmoothedCamDist < 0.f)
	{
		SmoothedCamDist = AllowedDist;
		CamClearSeconds = 1.f;
	}
	if (AllowedDist < SmoothedCamDist - 1.f)
	{
		CamClearSeconds = 0.f;
		SmoothedCamDist = FMath::FInterpTo(SmoothedCamDist, AllowedDist, DeltaSeconds, 18.f);
		if (SmoothedCamDist - AllowedDist > 60.f)
		{
			SmoothedCamDist = AllowedDist + 60.f;
		}
	}
	else if (AllowedDist > SmoothedCamDist + 1.f)
	{
		CamClearSeconds += DeltaSeconds;
		if (CamClearSeconds > 0.15f)
		{
			SmoothedCamDist = FMath::FInterpTo(SmoothedCamDist, AllowedDist, DeltaSeconds, 4.f);
		}
	}
	else
	{
		CamClearSeconds = 0.f;
	}

	const float FullDist = FMath::Max(FVector::Dist(Pivot, Desired), 1.f);
	FVector CamLoc = Pivot + (Desired - Pivot) * (FMath::Min(SmoothedCamDist, FullDist) / FullDist);
	// Never let the camera drop below the pelvis, and never look up from underneath the character.
	const float PelvisZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 45.f;
	if (!bFirstPerson && CamLoc.Z < PelvisZ)
	{
		CamLoc.Z = PelvisZ;
	}
	FollowCamera->SetWorldLocation(CamLoc);
	if (!bFirstPerson && Controller)
	{
		const float CamPitch = FRotator::NormalizeAxis(FollowCamera->GetComponentRotation().Pitch);
		const float MaxUp = (bADS && IsGunDrawn()) ? 46.f : 31.f;
		if (CamPitch > MaxUp)
		{
			FRotator Fix = FollowCamera->GetComponentRotation();
			Fix.Pitch = MaxUp;
			FollowCamera->SetWorldRotation(Fix);
		}
	}
}

bool ASkyburnProtocolCharacter::IsSprintForward() const
{
	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up) || PC->IsInputKeyDown(EKeys::Gamepad_LeftStick_Up))
		{
			return true;
		}
		if (PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY) > 0.3f)
		{
			return true;
		}
	}
	return false;
}

