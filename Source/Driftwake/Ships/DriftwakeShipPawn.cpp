// Copyright Driftwake. All Rights Reserved.

#include "Ships/DriftwakeShipPawn.h"
#include "Ships/DriftwakeShipCargoComponent.h"
#include "Ships/DriftwakeShipHUDWidget.h"
#include "Ships/DriftwakeShipTabletWidget.h"
#include "Ships/DriftwakeStarMapActor.h"
#include "Characters/DriftwakeCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Raids/AshwakeGameMode.h"
#include "Raids/StarMapSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/SearchlightPatrol.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Input/DriftwakeInputConfig.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "VFX/DriftwakeFXLibrary.h"
#include "Audio/DriftwakeAudioLibrary.h"
#include "World/AtmosphereBoundaryVolume.h"
#include "CollisionQueryParams.h"
#include "Engine/DamageEvents.h"
#include "Blueprint/UserWidget.h"

ADriftwakeShipPawn::ADriftwakeShipPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(FVector(180.f, 90.f, 50.f));
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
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

	auto MakeGear = [this, &CubeMesh](const FName& Name, const FVector& Location) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Gear = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Gear->SetupAttachment(Collision);
		Gear->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Gear->SetRelativeLocation(Location);
		if (CubeMesh.Succeeded())
		{
			Gear->SetStaticMesh(CubeMesh.Object);
			Gear->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.55f));
		}
		return Gear;
	};

	GearNose = MakeGear(TEXT("GearNose"), FVector(110.f, 0.f, -70.f));
	GearLeft = MakeGear(TEXT("GearLeft"), FVector(-70.f, -70.f, -70.f));
	GearRight = MakeGear(TEXT("GearRight"), FVector(-70.f, 70.f, -70.f));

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
	Movement->SetActive(false);

	Cargo = CreateDefaultSubobject<UInventoryComponent>(TEXT("Cargo"));
	ShipCargo = CreateDefaultSubobject<UDriftwakeShipCargoComponent>(TEXT("ShipCargo"));

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = true;
	bLanded = true;
	bGearDown = true;
}

void ADriftwakeShipPawn::BeginPlay()
{
	Super::BeginPlay();
	ApplyShipId(ShipId);
	ApplyHullVisuals();
	UpdateGearAnimation(0.f);

	if (HasAuthority())
	{
		FHitResult GroundHit;
		if (TraceLandingSurface(GroundHit))
		{
			EnterLandedState(GroundHit);
		}
	}
}

void ADriftwakeShipPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakeShipPawn, ShipId);
	DOREPLIFETIME(ADriftwakeShipPawn, EngineStartupProgress);
	DOREPLIFETIME(ADriftwakeShipPawn, bEnginesReady);
	DOREPLIFETIME(ADriftwakeShipPawn, bEngineStarting);
	DOREPLIFETIME(ADriftwakeShipPawn, bLanded);
	DOREPLIFETIME(ADriftwakeShipPawn, bGearDown);
	DOREPLIFETIME(ADriftwakeShipPawn, Hull);
	DOREPLIFETIME(ADriftwakeShipPawn, MaxHull);
	DOREPLIFETIME(ADriftwakeShipPawn, Shield);
	DOREPLIFETIME(ADriftwakeShipPawn, MaxShield);
	DOREPLIFETIME(ADriftwakeShipPawn, ResearchRanks);
	DOREPLIFETIME(ADriftwakeShipPawn, StoredPilot);
	DOREPLIFETIME(ADriftwakeShipPawn, LastCombatWorldTime);
}

void ADriftwakeShipPawn::OnRep_ShipId()
{
	ApplyShipId(ShipId);
}

void ADriftwakeShipPawn::ApplyShipId(EDriftwakeShipId InShipId)
{
	ShipId = InShipId;
	RefreshRuntimeStats(false);
	if (HasAuthority())
	{
		Hull = MaxHull;
		Shield = MaxShield;
	}
	ApplyHullVisuals();
}

void ADriftwakeShipPawn::ApplyResearchRanks(int32 Weapons, int32 Shields, int32 Engines, int32 CargoRank)
{
	if (!HasAuthority())
	{
		return;
	}
	ResearchRanks.Weapons = FMath::Clamp(Weapons, 0, 4);
	ResearchRanks.Shields = FMath::Clamp(Shields, 0, 4);
	ResearchRanks.Engines = FMath::Clamp(Engines, 0, 4);
	ResearchRanks.Cargo = FMath::Clamp(CargoRank, 0, 4);
	RefreshRuntimeStats(false);
}

void ADriftwakeShipPawn::RefreshRuntimeStats(bool bWarmRestart)
{
	FDriftwakeShipRow Fallback;
	Fallback.ShipId = ShipId;
	Fallback.DisplayName = FText::FromString(TEXT("Loan Skiff"));
	Fallback.MaxSpeed = 5200.f;
	Fallback.Acceleration = 3800.f;
	Fallback.BoostSpeed = 10000.f;
	Fallback.EngineStartupSeconds = 4.8f;
	Fallback.CargoSlots = 6;
	Fallback.Hull = 100.f;
	Fallback.Shield = 70.f;
	const FDriftwakeShipRow* Row = &Fallback;

	if (UDriftwakeGameInstance* GI = GetGameInstance<UDriftwakeGameInstance>())
	{
		if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
		{
			if (const FDriftwakeShipRow* Found = Catalog->FindShip(ShipId))
			{
				Row = Found;
			}
		}
	}

	RuntimeStats = FDriftwakeShipStats::Build(*Row, ResearchRanks, bWarmRestart);
	MaxHull = RuntimeStats.Hull;
	MaxShield = RuntimeStats.Shield;
	if (HasAuthority())
	{
		Hull = FMath::Clamp(Hull, 0.f, MaxHull);
		Shield = FMath::Clamp(Shield, 0.f, MaxShield);
	}
	if (ShipCargo)
	{
		ShipCargo->SetCargoCapacity(RuntimeStats.CargoSlots);
	}
	if (Movement)
	{
		Movement->MaxSpeed = RuntimeStats.MaxSpeed;
		Movement->Acceleration = RuntimeStats.Acceleration;
	}
}

void ADriftwakeShipPawn::ApplyHullVisuals()
{
	if (!HullMesh || !Collision)
	{
		return;
	}

	switch (ShipId)
	{
	case EDriftwakeShipId::Needlewake:
		HullMesh->SetRelativeScale3D(FVector(4.2f, 1.2f, 0.55f));
		Collision->SetBoxExtent(FVector(210.f, 60.f, 40.f));
		break;
	case EDriftwakeShipId::Holdfast:
		HullMesh->SetRelativeScale3D(FVector(4.4f, 2.4f, 1.15f));
		Collision->SetBoxExtent(FVector(220.f, 120.f, 70.f));
		break;
	case EDriftwakeShipId::Keelrunner:
		HullMesh->SetRelativeScale3D(FVector(3.8f, 1.9f, 0.85f));
		Collision->SetBoxExtent(FVector(190.f, 95.f, 52.f));
		break;
	case EDriftwakeShipId::LoanSkiff:
	default:
		HullMesh->SetRelativeScale3D(FVector(3.6f, 1.8f, 0.8f));
		Collision->SetBoxExtent(FVector(180.f, 90.f, 50.f));
		break;
	}
}

void ADriftwakeShipPawn::SetOwnerController(AController* InController)
{
	OwningController = InController;
}

void ADriftwakeShipPawn::Interact(APawn* InstigatorPawn)
{
	TryEnter(Cast<ADriftwakeCharacter>(InstigatorPawn));
}

FText ADriftwakeShipPawn::GetInteractPrompt() const
{
	return FText::FromString(TEXT("E  Enter ship"));
}

bool ADriftwakeShipPawn::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn != nullptr && StoredPilot == nullptr && Hull > 0.f;
}

bool ADriftwakeShipPawn::TryEnter(ADriftwakeCharacter* Character)
{
	if (!HasAuthority() || !Character || StoredPilot)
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
	Character->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Character->DisableInput(Cast<APlayerController>(PC));
	PC->Possess(this);

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bWarm = (Now - LastEngineStopTime) <= DriftwakeShipTuning::WarmRestartWindowSeconds;
	RefreshRuntimeStats(bWarm);
	EngineStartupProgress = 0.f;
	bEnginesReady = false;
	bEngineStarting = false;
	bAtmosphereExitDone = false;
	bExtractNotified = false;
	AtmosphereHoldTime = 0.f;
	return true;
}

void ADriftwakeShipPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	OwningController = NewController;
	EnsureLocalWidgets();
}

void ADriftwakeShipPawn::UnPossessed()
{
	DestroyLocalWidgets();
	Super::UnPossessed();
}

void ADriftwakeShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController());
	if (PC)
	{
		if (UDriftwakeInputConfig* Config = PC->GetInputConfig())
		{
			Config->EnsureReady(PC);
			if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
			{
				EIC->BindAction(Config->ShipMove, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Move);
				EIC->BindAction(Config->ShipMove, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::Move);
				EIC->BindAction(Config->ShipLook, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Look);
				EIC->BindAction(Config->ShipLift, ETriggerEvent::Triggered, this, &ADriftwakeShipPawn::Lift);
				EIC->BindAction(Config->ShipLift, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::Lift);
				EIC->BindAction(Config->ShipBoost, ETriggerEvent::Started, this, &ADriftwakeShipPawn::StartBoost);
				EIC->BindAction(Config->ShipBoost, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::StopBoost);
				EIC->BindAction(Config->ShipFire, ETriggerEvent::Started, this, &ADriftwakeShipPawn::Fire);
				EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Started, this, &ADriftwakeShipPawn::StartExitHold);
				EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::StopExitHold);
				EIC->BindAction(Config->ShipBail, ETriggerEvent::Started, this, &ADriftwakeShipPawn::StartEngineHold);
				EIC->BindAction(Config->ShipBail, ETriggerEvent::Completed, this, &ADriftwakeShipPawn::StopEngineHold);
				EIC->BindAction(Config->TogglePerspective, ETriggerEvent::Started, this, &ADriftwakeShipPawn::TogglePerspective);
			}
		}
	}

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &ADriftwakeShipPawn::ToggleGear);
		PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ADriftwakeShipPawn::StartEngineHold);
		PlayerInputComponent->BindKey(EKeys::F, IE_Released, this, &ADriftwakeShipPawn::StopEngineHold);
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ADriftwakeShipPawn::StartPrecision);
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ADriftwakeShipPawn::StopPrecision);
		PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ADriftwakeShipPawn::ToggleTablet);
		PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ADriftwakeShipPawn::ToggleLandedHold);
		PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ADriftwakeShipPawn::DivePressed);
		PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &ADriftwakeShipPawn::DiveReleased);
		PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ADriftwakeShipPawn::DivePressed);
		PlayerInputComponent->BindKey(EKeys::C, IE_Released, this, &ADriftwakeShipPawn::DiveReleased);
	}
}

void ADriftwakeShipPawn::Move(const FInputActionValue& Value)
{
	MoveAxis = Value.Get<FVector2D>();
}

void ADriftwakeShipPawn::Look(const FInputActionValue& Value)
{
	if (bTabletOpen || (LocalStarMap && LocalStarMap->IsOpen()))
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	const float Scale = bPrecision ? 0.35f : 1.f;
	AddControllerYawInput(Axis.X * Scale);
	AddControllerPitchInput(Axis.Y * Scale);
}

void ADriftwakeShipPawn::Lift(const FInputActionValue& Value)
{
	LiftAxis = Value.Get<float>();
}

void ADriftwakeShipPawn::StartBoost() { bBoost = true; }
void ADriftwakeShipPawn::StopBoost() { bBoost = false; }
void ADriftwakeShipPawn::StartPrecision() { bPrecision = true; }
void ADriftwakeShipPawn::StopPrecision() { bPrecision = false; }
void ADriftwakeShipPawn::StartEngineHold() { bEngineHold = true; }
void ADriftwakeShipPawn::StopEngineHold() { bEngineHold = false; }
void ADriftwakeShipPawn::DivePressed() { DiveAxis = -1.f; }
void ADriftwakeShipPawn::DiveReleased() { DiveAxis = 0.f; }

void ADriftwakeShipPawn::Fire()
{
	ServerFire();
}

void ADriftwakeShipPawn::ServerFire_Implementation()
{
	if (!RuntimeStats.bHasWeapons || !bEnginesReady)
	{
		return;
	}
	if (!IsCombatAllowed())
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastFireTime < RuntimeStats.FireDelaySeconds)
	{
		return;
	}
	LastFireTime = Now;
	TimeSinceCombat = 0.f;
	LastCombatWorldTime = Now;

	const FVector Start = GetActorLocation() + GetActorForwardVector() * 220.f;
	const FVector End = Start + GetActorForwardVector() * 15000.f;
	MulticastPlayShipFeel(static_cast<uint8>(EDriftwakeAudioEvent::Fire), static_cast<uint8>(EDriftwakeFX::Muzzle), Start);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeShipFire), true, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AActor* Target = Hit.GetActor())
		{
			float Damage = RuntimeStats.WeaponDamage;
			if (Cast<ADriftwakeCharacter>(Target) || Cast<ARaiderCharacter>(Target))
			{
				Damage = FMath::Max(3.f, RuntimeStats.WeaponDamage * 0.22f);
			}
			if (ADriftwakeShipPawn* OtherShip = Cast<ADriftwakeShipPawn>(Target))
			{
				OtherShip->ApplyShipDamage(Damage, this);
			}
			else
			{
				UDriftwakeCombatLibrary::ApplyZonedDamage(Target, Damage, EDriftwakeHitZone::Chest, this);
			}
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
	RequestExit(!bLanded);
}

void ADriftwakeShipPawn::ToggleGear()
{
	ServerToggleGear();
}

void ADriftwakeShipPawn::ServerToggleGear_Implementation()
{
	if (bLanded)
	{
		return;
	}
	bGearDown = !bGearDown;
	MulticastPlayShipFeel(static_cast<uint8>(EDriftwakeAudioEvent::Interact), static_cast<uint8>(EDriftwakeFX::Sparks), GetActorLocation());
}

void ADriftwakeShipPawn::ToggleTablet()
{
	if (LocalStarMap && LocalStarMap->IsOpen())
	{
		return;
	}

	bTabletOpen = !bTabletOpen;
	EnsureLocalWidgets();
	if (TabletWidget)
	{
		if (bTabletOpen)
		{
			TabletWidget->AddToViewport(15);
			TabletWidget->RefreshFromShip(this);
		}
		else
		{
			TabletWidget->RemoveFromParent();
		}
	}

	if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController()))
	{
		PC->SetMenuCursorVisible(bTabletOpen);
	}
}

void ADriftwakeShipPawn::ToggleLandedHold()
{
	if (!bLanded)
	{
		return;
	}
	bHoldOpen = !bHoldOpen;
	if (!bTabletOpen)
	{
		ToggleTablet();
	}
}

void ADriftwakeShipPawn::StowCargo()
{
	if (bLanded)
	{
		ServerStowCargo();
	}
}

void ADriftwakeShipPawn::ServerStowCargo_Implementation()
{
	if (!bLanded || !StoredPilot || !ShipCargo)
	{
		return;
	}

	UInventoryComponent* Pack = StoredPilot->GetInventory();
	if (!Pack)
	{
		return;
	}

	const TArray<FDriftwakeItemStack> Items = Pack->GetBackpack();
	for (const FDriftwakeItemStack& Stack : Items)
	{
		if (ShipCargo->AddToCargo(Stack))
		{
			Pack->RemoveItem(Stack.ItemId, Stack.Quantity);
			if (Cargo)
			{
				Cargo->AddItem(Stack);
			}
		}
	}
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
		: GetActorLocation() + GetActorRightVector() * 180.f + FVector(0.f, 0.f, 40.f);

	Pilot->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Pilot->SetActorLocation(ExitLoc);
	Pilot->SetActorHiddenInGame(false);
	Pilot->SetActorEnableCollision(true);
	PC->Possess(Pilot);
	Pilot->EnableInput(Cast<APlayerController>(PC));
	StoredPilot = nullptr;

	bEnginesReady = false;
	bEngineStarting = false;
	EngineStartupProgress = 0.f;
	LastEngineStopTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	bExitHolding = false;
	ExitHoldTime = 0.f;
}

void ADriftwakeShipPawn::ServerSetFlightInput_Implementation(FVector2D InMove, float InLift, bool bInBoost, bool bInPrecision, bool bInEngineHold)
{
	MoveAxis = InMove;
	LiftAxis = InLift;
	bBoost = bInBoost;
	bPrecision = bInPrecision;
	bEngineHold = bInEngineHold;
}

void ADriftwakeShipPawn::SendLocalInput()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	const float CombinedLift = FMath::Clamp(LiftAxis + DiveAxis, -1.f, 1.f);
	if (!HasAuthority())
	{
		ServerSetFlightInput(MoveAxis, CombinedLift, bBoost, bPrecision, bEngineHold || MoveAxis.Y > 0.55f);
	}
	else
	{
		LiftAxis = CombinedLift;
		if (MoveAxis.Y > 0.55f)
		{
			bEngineHold = true;
		}
	}
}

void ADriftwakeShipPawn::PollFallbackKeys()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !IsLocallyControlled())
	{
		return;
	}

	if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C))
	{
		DiveAxis = -1.f;
	}
	if (PC->IsInputKeyDown(EKeys::F) || PC->IsInputKeyDown(EKeys::W))
	{
		if (!bEnginesReady)
		{
			bEngineHold = true;
		}
	}
	if (bLanded && PC->WasInputKeyJustPressed(EKeys::F))
	{
		StowCargo();
	}
}

bool ADriftwakeShipPawn::TraceLandingSurface(FHitResult& OutHit) const
{
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, 800.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeShipLand), false, this);
	if (StoredPilot)
	{
		Params.AddIgnoredActor(StoredPilot);
	}
	if (!GetWorld())
	{
		return false;
	}
	if (GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_WorldStatic, Params))
	{
		return true;
	}
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_WorldDynamic, Params);
}

bool ADriftwakeShipPawn::CanLandNow(const FHitResult& GroundHit) const
{
	if (!bGearDown || !GroundHit.bBlockingHit)
	{
		return false;
	}

	const float HeightAboveLandedPose = (GetActorLocation().Z - GroundHit.ImpactPoint.Z) - DriftwakeShipTuning::ShipClearanceCm;
	if (HeightAboveLandedPose > DriftwakeShipTuning::LandMaxAltitudeCm)
	{
		return false;
	}
	if (FlightVelocity.Size() > DriftwakeShipTuning::LandMaxSpeedCms)
	{
		return false;
	}

	const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(GroundHit.ImpactNormal.Z, -1.f, 1.f)));
	return Slope <= DriftwakeShipTuning::LandMaxSlopeDegrees;
}

void ADriftwakeShipPawn::EnterLandedState(const FHitResult& GroundHit)
{
	bLanded = true;
	bGearDown = true;
	FlightVelocity = FVector::ZeroVector;
	const FVector Snap = GroundHit.ImpactPoint + FVector(0.f, 0.f, DriftwakeShipTuning::ShipClearanceCm);
	SetActorLocation(Snap, false);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	if (HasAuthority())
	{
		MulticastPlayShipFeel(static_cast<uint8>(EDriftwakeAudioEvent::Land), static_cast<uint8>(EDriftwakeFX::Dust), Snap);
	}
}

void ADriftwakeShipPawn::BeginTakeoff()
{
	bLanded = false;
	TakeoffGraceRemaining = DriftwakeShipTuning::TakeoffGraceSeconds;
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	const FVector Lifted = GetActorLocation() + FVector(0.f, 0.f, 80.f);
	SetActorLocation(Lifted, false);
	FlightVelocity.Z = FMath::Max(FlightVelocity.Z, 900.f);
}

void ADriftwakeShipPawn::UpdateLandingAndTakeoff(float DeltaSeconds)
{
	if (TakeoffGraceRemaining > 0.f)
	{
		TakeoffGraceRemaining -= DeltaSeconds;
	}

	if (bLanded)
	{
		FlightVelocity = FVector::ZeroVector;
		const bool bWantTakeoff = bEnginesReady && (MoveAxis.Y > 0.2f || LiftAxis > 0.2f || bBoost);
		if (bWantTakeoff && HasAuthority())
		{
			BeginTakeoff();
		}
		return;
	}

	if (!HasAuthority() || TakeoffGraceRemaining > 0.f)
	{
		return;
	}

	FHitResult GroundHit;
	if (TraceLandingSurface(GroundHit) && CanLandNow(GroundHit))
	{
		EnterLandedState(GroundHit);
	}
}

void ADriftwakeShipPawn::UpdateEngineStartup(float DeltaSeconds)
{
	if (!HasAuthority() || !StoredPilot)
	{
		return;
	}

	if (bEnginesReady)
	{
		bEngineStarting = false;
		return;
	}

	const bool bWantStart = bEngineHold || MoveAxis.Y > 0.55f;
	bEngineStarting = bWantStart;
	if (!bWantStart)
	{
		return;
	}

	EngineStartupProgress = FMath::Clamp(EngineStartupProgress + DeltaSeconds / FMath::Max(0.1f, RuntimeStats.EngineStartupSeconds), 0.f, 1.f);
	if (EngineStartupProgress >= 1.f)
	{
		bEnginesReady = true;
		bEngineStarting = false;
		MulticastPlayShipFeel(static_cast<uint8>(EDriftwakeAudioEvent::ShipEngine), static_cast<uint8>(EDriftwakeFX::EngineExhaust), GetActorLocation());
	}
}

void ADriftwakeShipPawn::SimulateFlight(float DeltaSeconds)
{
	if (bLanded || !bEnginesReady || bTabletOpen || (LocalStarMap && LocalStarMap->IsOpen()))
	{
		return;
	}

	const FRotator ControlRot = GetControlRotation();
	const FRotator TargetRot(ControlRot.Pitch, ControlRot.Yaw, 0.f);
	const float TurnRate = 4.5f * RuntimeStats.Handling * (bPrecision ? 0.45f : 1.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaSeconds, TurnRate));

	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	const FVector Up = FVector::UpVector;
	FVector Wish = Forward * MoveAxis.Y + Right * MoveAxis.X + Up * LiftAxis;
	if (!Wish.IsNearlyZero())
	{
		Wish.Normalize();
	}

	const float Accel = (bBoost ? RuntimeStats.BoostAcceleration : RuntimeStats.Acceleration);
	const float MaxSpeed = (bBoost ? RuntimeStats.BoostSpeed : RuntimeStats.MaxSpeed) * (bGearDown ? 0.82f : 1.f);
	FlightVelocity += Wish * Accel * DeltaSeconds;
	if (Wish.IsNearlyZero())
	{
		FlightVelocity = FMath::VInterpTo(FlightVelocity, FVector::ZeroVector, DeltaSeconds, 1.6f);
	}
	FlightVelocity = FlightVelocity.GetClampedToMaxSize(MaxSpeed);

	const FVector Delta = FlightVelocity * DeltaSeconds;
	FHitResult Hit;
	AddActorWorldOffset(Delta, TakeoffGraceRemaining <= 0.f, &Hit);
	if (Hit.bBlockingHit)
	{
		FlightVelocity = FVector::VectorPlaneProject(FlightVelocity, Hit.ImpactNormal);
		if (Hit.ImpactNormal.Z > 0.55f && CanLandNow(Hit))
		{
			EnterLandedState(Hit);
		}
		else if (Hit.ImpactNormal.Z > 0.2f)
		{
			// Keep the hull from burying itself in the ground or a roof.
			AddActorWorldOffset(Hit.ImpactNormal * 8.f, false);
		}
	}
}

FVector ADriftwakeShipPawn::GetAtmosphereOrigin() const
{
	return FVector::ZeroVector;
}

bool ADriftwakeShipPawn::IsOutsideAtmosphere() const
{
	if (const AAtmosphereBoundaryVolume* Volume = AAtmosphereBoundaryVolume::FindInWorld(this))
	{
		return Volume->IsPastLeaveMargin(GetActorLocation());
	}

	const FVector Loc = GetActorLocation();
	const FVector Origin = GetAtmosphereOrigin();
	const float Horizontal = FVector::Dist2D(Loc, Origin);
	const float Ceiling = DriftwakeShipTuning::AtmosphereCeilingCm + DriftwakeShipTuning::LeaveMarginCm;
	const float Radius = DriftwakeShipTuning::ZoneRadiusCm + DriftwakeShipTuning::LeaveMarginCm;
	return Loc.Z >= Ceiling || Horizontal >= Radius;
}

bool ADriftwakeShipPawn::IsBeingChased() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(World, ADriftwakeShipPawn::StaticClass(), Ships);
	for (AActor* Actor : Ships)
	{
		if (Actor && Actor != this && FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= DriftwakeShipTuning::ChaseRadiusCm)
		{
			if (const ADriftwakeShipPawn* Other = Cast<ADriftwakeShipPawn>(Actor))
			{
				if (Other->HasPilot())
				{
					return true;
				}
			}
		}
	}

	TArray<AActor*> Raiders;
	UGameplayStatics::GetAllActorsOfClass(World, ARaiderCharacter::StaticClass(), Raiders);
	for (AActor* Actor : Raiders)
	{
		if (Actor && FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= DriftwakeShipTuning::ChaseRadiusCm * 0.6f)
		{
			return true;
		}
	}

	TArray<AActor*> Lights;
	UGameplayStatics::GetAllActorsOfClass(World, ASearchlightPatrol::StaticClass(), Lights);
	for (AActor* Actor : Lights)
	{
		if (Actor && FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= 4000.f)
		{
			return true;
		}
	}

	const float Now = World->GetTimeSeconds();
	return (Now - LastCombatWorldTime) < 2.5f;
}

void ADriftwakeShipPawn::UpdateAtmosphereExit(float DeltaSeconds)
{
	ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(GetController());
	if (!PC || !PC->IsLocalController() || bAtmosphereExitDone)
	{
		return;
	}

	if (!IsOutsideAtmosphere())
	{
		if (AtmosphereHoldTime > 0.f)
		{
			AtmosphereHoldTime = 0.f;
			PC->SetAtmosphereHoldProgress(0.f, false);
		}
		return;
	}

	if (IsBeingChased())
	{
		PC->SetAtmosphereHoldProgress(FMath::Clamp(AtmosphereHoldTime / DriftwakeConstants::AtmosphereExitHoldSeconds, 0.f, 1.f), true);
		return;
	}

	AtmosphereHoldTime += DeltaSeconds;
	const float Progress = FMath::Clamp(AtmosphereHoldTime / DriftwakeConstants::AtmosphereExitHoldSeconds, 0.f, 1.f);
	PC->SetAtmosphereHoldProgress(Progress, true);
	if (Progress >= 1.f)
	{
		AtmosphereHoldTime = 0.f;
		PC->SetAtmosphereHoldProgress(0.f, false);
		bAtmosphereExitDone = true;
		PC->ServerRequestAtmosphereExit();
		ServerCompleteAtmosphereExit();
		OpenStarMapTransition();
	}
}

void ADriftwakeShipPawn::ServerCompleteAtmosphereExit_Implementation()
{
	CompleteAtmosphereExit();
}

void ADriftwakeShipPawn::CompleteAtmosphereExit()
{
	if (!HasAuthority() || bExtractNotified)
	{
		return;
	}

	bExtractNotified = true;
	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake)
	{
		if (AAshwakeGameMode* Raid = GetWorld()->GetAuthGameMode<AAshwakeGameMode>())
		{
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				Raid->NotifyPlayerExtracted(PC);
			}
		}
	}
}

void ADriftwakeShipPawn::OpenStarMapTransition()
{
	if (!IsLocallyControlled() || !GetWorld())
	{
		return;
	}

	if (!LocalStarMap)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LocalStarMap = GetWorld()->SpawnActor<ADriftwakeStarMapActor>(ADriftwakeStarMapActor::StaticClass(), FVector(0.f, 0.f, 80000.f), FRotator::ZeroRotator, Params);
	}
	if (LocalStarMap)
	{
		LocalStarMap->OpenFor(Cast<APlayerController>(GetController()));
	}
}

bool ADriftwakeShipPawn::IsCombatAllowed() const
{
	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (!GS)
	{
		return true;
	}
	if (GS->bSafeZone || !GS->bCombatEnabled || GS->GetCurrentPlanet() == EDriftwakePlanet::Haven)
	{
		return false;
	}
	return true;
}

void ADriftwakeShipPawn::ApplyShipDamage(float Damage, AActor* InstigatorActor)
{
	(void)InstigatorActor;
	if (!HasAuthority() || Damage <= 0.f || !IsCombatAllowed())
	{
		return;
	}

	TimeSinceCombat = 0.f;
	LastCombatWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	float Remaining = Damage;
	if (Shield > 0.f)
	{
		const float Absorbed = FMath::Min(Shield, Remaining);
		Shield -= Absorbed;
		Remaining -= Absorbed;
	}
	if (Remaining > 0.f)
	{
		Hull = FMath::Max(0.f, Hull - Remaining);
	}

	MulticastPlayShipFeel(static_cast<uint8>(EDriftwakeAudioEvent::Hit), static_cast<uint8>(EDriftwakeFX::Sparks), GetActorLocation());

	if (Hull <= 0.f && StoredPilot)
	{
		RequestExit(true);
	}
}

float ADriftwakeShipPawn::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	(void)DamageEvent;
	(void)EventInstigator;
	ApplyShipDamage(DamageAmount, DamageCauser);
	return DamageAmount;
}

void ADriftwakeShipPawn::UpdateCombatRegen(float DeltaSeconds)
{
	TimeSinceCombat += DeltaSeconds;
	if (!HasAuthority())
	{
		return;
	}
	if (TimeSinceCombat >= DriftwakeShipTuning::ShieldRegenDelaySeconds && Shield < MaxShield)
	{
		Shield = FMath::Min(MaxShield, Shield + RuntimeStats.ShieldRegenPerSecond * DeltaSeconds);
	}
}

void ADriftwakeShipPawn::UpdateGearAnimation(float DeltaSeconds)
{
	const float Target = bGearDown ? 1.f : 0.f;
	GearAlpha = FMath::FInterpTo(GearAlpha, Target, DeltaSeconds, 6.f);
	const float Z = FMath::Lerp(-20.f, -70.f, GearAlpha);
	const float ScaleZ = FMath::Lerp(0.12f, 0.55f, GearAlpha);
	auto Place = [Z, ScaleZ](UStaticMeshComponent* Gear)
	{
		if (Gear)
		{
			FVector Loc = Gear->GetRelativeLocation();
			Loc.Z = Z;
			Gear->SetRelativeLocation(Loc);
			Gear->SetRelativeScale3D(FVector(0.18f, 0.18f, ScaleZ));
			Gear->SetVisibility(ScaleZ > 0.14f);
		}
	};
	Place(GearNose);
	Place(GearLeft);
	Place(GearRight);
}

void ADriftwakeShipPawn::SpawnManeuverFX()
{
	if (FMath::Abs(MoveAxis.X) > 0.2f)
	{
		const FVector Side = GetActorLocation() + GetActorRightVector() * (MoveAxis.X > 0.f ? -90.f : 90.f);
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::EngineExhaust, Side, GetActorRotation());
	}
	if (FMath::Abs(LiftAxis) > 0.2f)
	{
		const FVector Vent = GetActorLocation() + FVector(0.f, 0.f, LiftAxis > 0.f ? -60.f : 60.f);
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::Smoke, Vent, GetActorRotation());
	}
}

void ADriftwakeShipPawn::UpdatePresentation(float DeltaSeconds)
{
	ExhaustTimer -= DeltaSeconds;
	ManeuverTimer -= DeltaSeconds;
	EngineAudioTimer -= DeltaSeconds;

	if (bEnginesReady && ExhaustTimer <= 0.f)
	{
		ExhaustTimer = 0.18f;
		const FVector ExhaustLoc = GetActorLocation() - GetActorForwardVector() * 200.f;
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::EngineExhaust, ExhaustLoc, GetActorRotation());
	}

	if (bEnginesReady && ManeuverTimer <= 0.f && !bLanded)
	{
		ManeuverTimer = 0.12f;
		SpawnManeuverFX();
	}

	if (IsLocallyControlled() && (bEnginesReady || bEngineStarting) && EngineAudioTimer <= 0.f)
	{
		EngineAudioTimer = bEngineStarting ? 0.35f : 0.55f;
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::ShipEngine, GetActorLocation(), RuntimeStats.Tier);
	}

	if (FollowCamera && CockpitCamera)
	{
		const float TargetFOV = bPrecision ? 78.f : DriftwakeConstants::DefaultCameraFOV;
		FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, 8.f));
		CockpitCamera->SetFieldOfView(FollowCamera->FieldOfView);
	}
}

void ADriftwakeShipPawn::EnsureLocalWidgets()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (!ShipHud)
	{
		ShipHud = CreateWidget<UDriftwakeShipHUDWidget>(PC, UDriftwakeShipHUDWidget::StaticClass());
		if (ShipHud)
		{
			ShipHud->AddToViewport(5);
		}
	}
	if (!TabletWidget)
	{
		TabletWidget = CreateWidget<UDriftwakeShipTabletWidget>(PC, UDriftwakeShipTabletWidget::StaticClass());
	}
}

void ADriftwakeShipPawn::DestroyLocalWidgets()
{
	if (ShipHud)
	{
		ShipHud->RemoveFromParent();
		ShipHud = nullptr;
	}
	if (TabletWidget)
	{
		TabletWidget->RemoveFromParent();
		TabletWidget = nullptr;
	}
	bTabletOpen = false;
}

void ADriftwakeShipPawn::UpdateLocalHud()
{
	if (ShipHud)
	{
		ShipHud->RefreshFromShip(this);
	}
	if (bTabletOpen && TabletWidget)
	{
		TabletWidget->RefreshFromShip(this);
	}
}

float ADriftwakeShipPawn::GetExitHoldProgress() const
{
	const float Needed = bLanded ? DriftwakeShipTuning::ParkedExitHoldSeconds : DriftwakeShipTuning::BailExitHoldSeconds;
	return FMath::Clamp(ExitHoldTime / Needed, 0.f, 1.f);
}

float ADriftwakeShipPawn::GetHullPercent() const
{
	return MaxHull > 0.f ? Hull / MaxHull : 0.f;
}

float ADriftwakeShipPawn::GetShieldPercent() const
{
	return MaxShield > 0.f ? Shield / MaxShield : 0.f;
}

FText ADriftwakeShipPawn::GetFlightPrompt() const
{
	if (!StoredPilot)
	{
		return FText::FromString(TEXT("E  Enter ship"));
	}
	if (!bEnginesReady)
	{
		return FText::FromString(TEXT("Hold W or F to start engines"));
	}
	if (bLanded)
	{
		return FText::FromString(TEXT("W takeoff   G gear   H hold   Hold E exit"));
	}
	return FText::FromString(bGearDown ? TEXT("G raise gear   Hold E bail") : TEXT("G gear   Hold E bail"));
}

void ADriftwakeShipPawn::MulticastPlayShipFeel_Implementation(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location)
{
	UDriftwakeAudioLibrary::PlayEvent(this, static_cast<EDriftwakeAudioEvent>(AudioEvent), Location, RuntimeStats.Tier);
	UDriftwakeFXLibrary::SpawnFX(this, static_cast<EDriftwakeFX>(FX), Location, GetActorRotation());
}

void ADriftwakeShipPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PollFallbackKeys();
	SendLocalInput();
	UpdateEngineStartup(DeltaSeconds);
	UpdateLandingAndTakeoff(DeltaSeconds);

	if (HasAuthority() || IsLocallyControlled())
	{
		SimulateFlight(DeltaSeconds);
	}

	if (IsLocallyControlled() && bExitHolding && !(LocalStarMap && LocalStarMap->IsOpen()))
	{
		ExitHoldTime += DeltaSeconds;
		if (GetExitHoldProgress() >= 1.f)
		{
			bExitHolding = false;
			ExitHoldTime = 0.f;
			FinishExit();
		}
	}

	UpdateAtmosphereExit(DeltaSeconds);
	UpdateCombatRegen(DeltaSeconds);
	UpdateGearAnimation(DeltaSeconds);
	UpdatePresentation(DeltaSeconds);

	if (IsLocallyControlled())
	{
		EnsureLocalWidgets();
		UpdateLocalHud();
	}

	if (!IsLocallyControlled() && !HasAuthority())
	{
		MoveAxis = FVector2D::ZeroVector;
	}
}

void ADriftwakeShipPawn::TogglePerspective()
{
	bFirstPerson = !bFirstPerson;
	FollowCamera->SetActive(!bFirstPerson);
	CockpitCamera->SetActive(bFirstPerson);
}
