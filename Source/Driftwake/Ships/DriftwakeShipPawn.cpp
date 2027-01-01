// Copyright Driftwake. All Rights Reserved.

#include "Ships/DriftwakeShipPawn.h"
#include "Characters/DriftwakeCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Framework/DriftwakeGameState.h"
#include "Raids/AshwakeGameMode.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Raids/StarMapSubsystem.h"
#include "Input/DriftwakeInputConfig.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "VFX/DriftwakeFXLibrary.h"
#include "Audio/DriftwakeAudioLibrary.h"

ADriftwakeShipPawn::ADriftwakeShipPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(FVector(180.f, 90.f, 50.f));
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	SetRootComponent(Collision);

	HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
	HullMesh->SetupAttachment(Collision);
	HullMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		HullMesh->SetStaticMesh(CubeMesh.Object);
		HullMesh->SetRelativeScale3D(FVector(3.6f, 1.8f, 0.8f));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(Collision);
	CameraBoom->TargetArmLength = 700.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 120.f);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(Collision);
	CockpitCamera->SetRelativeLocation(FVector(80.f, 0.f, 40.f));
	CockpitCamera->bUsePawnControlRotation = true;
	CockpitCamera->SetActive(false);

	Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
	Movement->MaxSpeed = 5200.f;
	Movement->Acceleration = 3800.f;
	Movement->Deceleration = 3200.f;

	Cargo = CreateDefaultSubobject<UInventoryComponent>(TEXT("Cargo"));

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = true;
}

void ADriftwakeShipPawn::BeginPlay()
{
	Super::BeginPlay();
	ApplyShipId(ShipId);
}

void ADriftwakeShipPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakeShipPawn, ShipId);
	DOREPLIFETIME(ADriftwakeShipPawn, EngineStartupProgress);
	DOREPLIFETIME(ADriftwakeShipPawn, bEnginesReady);
}

void ADriftwakeShipPawn::ApplyShipId(EDriftwakeShipId InShipId)
{
	ShipId = InShipId;
	if (UDriftwakeGameInstance* GI = GetGameInstance<UDriftwakeGameInstance>())
	{
		if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
		{
			if (const FDriftwakeShipRow* Row = Catalog->FindShip(InShipId))
			{
				CruiseSpeed = Row->MaxSpeed;
				BoostSpeed = Row->BoostSpeed;
				Movement->MaxSpeed = Row->MaxSpeed;
				Movement->Acceleration = Row->Acceleration;
				EngineStartupSeconds = Row->EngineStartupSeconds;
				bHasWeapons = Row->bHasWeapons;
				WeaponDamage = Row->WeaponDamage;
			}
		}
	}
}

void ADriftwakeShipPawn::SetOwnerController(AController* InController)
{
	OwningController = InController;
}

bool ADriftwakeShipPawn::TryEnter(ADriftwakeCharacter* Character)
{
	if (!HasAuthority() || !Character)
	{
		return false;
	}

	AController* PC = Character->GetController();
	if (!PC)
	{
		return false;
	}

	StoredPilot = Character;
	Character->SetActorHiddenInGame(true);
	Character->SetActorEnableCollision(false);
	Character->DisableInput(Cast<APlayerController>(PC));
	PC->Possess(this);
	EngineStartupProgress = 0.f;
	bEnginesReady = false;
	return true;
}

void ADriftwakeShipPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	OwningController = NewController;
}

void ADriftwakeShipPawn::UnPossessed()
{
	Super::UnPossessed();
}

void ADriftwakeShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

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
		EIC->BindAction(Config->ShipMove, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Move);
		EIC->BindAction(Config->ShipLook, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Look);
		EIC->BindAction(Config->ShipLift, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Lift);
		EIC->BindAction(Config->ShipBoost, ETriggerEvent::Started, this, &ADriftwakeShipPawn::StartBoost);
		EIC->BindAction(Config->ShipBoost, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::StopBoost);
		EIC->BindAction(Config->ShipFire, ETriggerEvent::Started, this, &ADriftwakeShipPawn::Fire);
		EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Started, this, &ADriftwakeShipPawn::StartExitHold);
		EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::StopExitHold);
		EIC->BindAction(Config->ShipBail, ETriggerEvent::Started, this, &ADriftwakeShipPawn::Bail);
		EIC->BindAction(Config->TogglePerspective, ETriggerEvent::Started, this, &ADriftwakeShipPawn::TogglePerspective);
	}
}

void ADriftwakeShipPawn::Move(const FInputActionValue& Value)
{
	MoveAxis = Value.Get<FVector2D>();
}

void ADriftwakeShipPawn::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ADriftwakeShipPawn::Lift(const FInputActionValue& Value)
{
	LiftAxis = Value.Get<float>();
}

void ADriftwakeShipPawn::StartBoost()
{
	bBoost = true;
}

void ADriftwakeShipPawn::StopBoost()
{
	bBoost = false;
}

void ADriftwakeShipPawn::Fire()
{
	ServerFire();
}

void ADriftwakeShipPawn::ServerFire_Implementation()
{
	if (!bHasWeapons)
	{
		return;
	}

	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return;
	}

	const FVector Start = GetActorLocation() + GetActorForwardVector() * 220.f;
	const FVector End = Start + GetActorForwardVector() * 15000.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeShipFire), true, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AActor* Target = Hit.GetActor())
		{
			float Damage = WeaponDamage;
			if (Cast<ADriftwakeCharacter>(Target) || Cast<ARaiderCharacter>(Target))
			{
				Damage = FMath::Max(3.f, WeaponDamage * 0.22f);
			}
			UDriftwakeCombatLibrary::ApplyZonedDamage(Target, Damage, EDriftwakeHitZone::Chest, this);
		}
	}
}

void ADriftwakeShipPawn::StartExitHold()
{
	bExitHolding = true;
}

void ADriftwakeShipPawn::StopExitHold()
{
	bExitHolding = false;
	ExitHoldTime = 0.f;
	if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController()))
	{
		PC->SetAtmosphereHoldProgress(0.f, false);
	}
}

void ADriftwakeShipPawn::Bail()
{
	ServerBail();
}

void ADriftwakeShipPawn::ServerBail_Implementation()
{
	RequestExit(true);
}

void ADriftwakeShipPawn::FinishExit()
{
	ServerFinishExit();
}

void ADriftwakeShipPawn::ServerFinishExit_Implementation()
{
	RequestExit(false);
}

void ADriftwakeShipPawn::RequestExit(bool bBail)
{
	if (!HasAuthority())
	{
		return;
	}

	AController* PC = GetController();
	ADriftwakeCharacter* Pilot = StoredPilot.Get();
	if (!PC || !Pilot)
	{
		return;
	}

	const FVector ExitLoc = bBail
		? GetActorLocation() + FVector(0.f, 0.f, -80.f)
		: GetActorLocation() + GetActorRightVector() * 180.f + FVector(0.f, 0.f, -40.f);

	Pilot->SetActorLocation(ExitLoc);
	Pilot->SetActorHiddenInGame(false);
	Pilot->SetActorEnableCollision(true);
	PC->Possess(Pilot);
	Pilot->EnableInput(Cast<APlayerController>(PC));
	StoredPilot.Reset();
}

bool ADriftwakeShipPawn::IsAboveAtmosphere() const
{
	return GetActorLocation().Z >= AtmosphereAltitude;
}

void ADriftwakeShipPawn::UpdateAtmosphereExit(float DeltaSeconds)
{
	ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	if (IsAboveAtmosphere() && bExitHolding)
	{
		ExitHoldTime += DeltaSeconds;
		const float Progress = FMath::Clamp(ExitHoldTime / DriftwakeConstants::AtmosphereExitHoldSeconds, 0.f, 1.f);
		PC->SetAtmosphereHoldProgress(Progress, true);
		if (Progress >= 1.f)
		{
			bExitHolding = false;
			ExitHoldTime = 0.f;
			PC->SetAtmosphereHoldProgress(0.f, false);
			PC->ServerRequestAtmosphereExit();
		}
	}
	else if (!IsAboveAtmosphere() && bExitHolding)
	{
		ExitHoldTime += DeltaSeconds;
		const float Progress = FMath::Clamp(ExitHoldTime / 1.25f, 0.f, 1.f);
		PC->SetAtmosphereHoldProgress(Progress, true);
		if (Progress >= 1.f)
		{
			bExitHolding = false;
			ExitHoldTime = 0.f;
			PC->SetAtmosphereHoldProgress(0.f, false);
			FinishExit();
		}
	}
}

void ADriftwakeShipPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bEnginesReady)
	{
		EngineStartupProgress = FMath::Clamp(EngineStartupProgress + DeltaSeconds / FMath::Max(0.1f, EngineStartupSeconds), 0.f, 1.f);
		if (EngineStartupProgress >= 1.f)
		{
			bEnginesReady = true;
		}
	}

	ExhaustTimer -= DeltaSeconds;
	if (bEnginesReady && ExhaustTimer <= 0.f)
	{
		ExhaustTimer = 0.18f;
		const FVector ExhaustLoc = GetActorLocation() - GetActorForwardVector() * 200.f;
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::EngineExhaust, ExhaustLoc, GetActorRotation());
		if (IsLocallyControlled())
		{
			UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::ShipEngine, ExhaustLoc);
		}
	}

	if (Movement)
	{
		Movement->MaxSpeed = bBoost ? BoostSpeed : CruiseSpeed;
	}

	if (IsLocallyControlled() && bEnginesReady)
	{
		const FRotator ControlRot = GetControlRotation();
		const FVector Forward = FRotationMatrix(ControlRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(ControlRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(Forward, MoveAxis.Y);
		AddMovementInput(Right, MoveAxis.X);
		AddMovementInput(FVector::UpVector, LiftAxis);
	}

	UpdateAtmosphereExit(DeltaSeconds);

	if (HasAuthority() && IsAboveAtmosphere())
	{
		if (AAshwakeGameMode* Raid = GetWorld()->GetAuthGameMode<AAshwakeGameMode>())
		{
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				Raid->NotifyPlayerExtracted(PC);
			}
		}
	}

	MoveAxis = FVector2D::ZeroVector;
	LiftAxis = 0.f;
}

void ADriftwakeShipPawn::TogglePerspective()
{
	bFirstPerson = !bFirstPerson;
	FollowCamera->SetActive(!bFirstPerson);
	CockpitCamera->SetActive(bFirstPerson);
}
