// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolShipPawn.h"
#include "PhysicsEngine/BodySetup.h"
#include "Ships/SkyburnProtocolShipVisual.h"
#include "Ships/SkyburnProtocolC2Gear.h"
#include "Components/PointLightComponent.h"
#include "Ships/SkyburnProtocolShipCargoComponent.h"
#include "Ships/SkyburnProtocolShipHUDWidget.h"
#include "Ships/SkyburnProtocolShipTabletWidget.h"
#include "Ships/SkyburnProtocolStarMapActor.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Raids/AshwakeGameMode.h"
#include "Raids/StarMapSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Raids/SearchlightPatrol.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Input/SkyburnProtocolInputConfig.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/SpringArmComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/World.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "VFX/SkyburnProtocolFXLibrary.h"
#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "World/AtmosphereBoundaryVolume.h"
#include "CollisionQueryParams.h"
#include "Engine/DamageEvents.h"
#include "Blueprint/UserWidget.h"

ASkyburnProtocolShipPawn::ASkyburnProtocolShipPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(FVector(180.f, 90.f, 50.f));
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	SetRootComponent(Collision);

	PawnBarrier = CreateDefaultSubobject<UBoxComponent>(TEXT("PawnBarrier"));
	PawnBarrier->SetupAttachment(Collision);
	PawnBarrier->InitBoxExtent(FVector(483.f, 288.f, 400.f));
	PawnBarrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PawnBarrier->SetCollisionObjectType(ECC_WorldDynamic);
	PawnBarrier->SetCollisionResponseToAllChannels(ECR_Ignore);
	PawnBarrier->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	PawnBarrier->SetGenerateOverlapEvents(false);
	PawnBarrier->SetHiddenInGame(true);

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->SetupAttachment(Collision);
	InteractSphere->InitSphereRadius(400.f);
	InteractSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
	HullMesh->SetupAttachment(Collision);
	HullMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanopyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CanopyMesh"));
	CanopyMesh->SetupAttachment(HullMesh);
	CanopyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EngineLMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EngineLMesh"));
	EngineLMesh->SetupAttachment(HullMesh);
	EngineLMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EngineRMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EngineRMesh"));
	EngineRMesh->SetupAttachment(HullMesh);
	EngineRMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GearMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GearMesh"));
	GearMesh->SetupAttachment(HullMesh);
	GearMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		HullMesh->SetStaticMesh(CubeMesh.Object);
		HullMesh->SetRelativeScale3D(FVector(3.6f, 1.8f, 0.8f));
	}

	auto MakeGear = [this](const FName& Name, const FVector& Location) -> UStaticMeshComponent*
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
	CameraBoom->TargetArmLength = ShipCameraArmLength;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.5f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 10.f;
	CameraBoom->SocketOffset = ShipCameraSocketOffset;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 35.f;
	CameraBoom->ProbeChannel = ECC_Camera;
	CameraBoom->SetRelativeRotation(FRotator(-10.f, 180.f, 0.f));

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->SetFieldOfView(ShipCameraBaseFOV);
	FollowCamera->bUsePawnControlRotation = false;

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
	ShipCargo = CreateDefaultSubobject<USkyburnProtocolShipCargoComponent>(TEXT("ShipCargo"));

	// The mouse orbits the camera; SimulateFlight turns the ship toward that aim.
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bLanded = true;
	bGearDown = true;
	ApplyShipPawnCollision();
}

void ASkyburnProtocolShipPawn::ApplyShipPawnCollision()
{
	TArray<UPrimitiveComponent*> Primitives;
	GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Prim : Primitives)
	{
		if (!Prim)
		{
			continue;
		}
		Prim->CanCharacterStepUpOn = ECB_No;
		Prim->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
	}
	if (Collision)
	{
		Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	if (InteractSphere)
	{
		InteractSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		InteractSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
		InteractSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		InteractSphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		InteractSphere->SetGenerateOverlapEvents(true);
	}
	if (HullMesh)
	{
		HullMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
}

void ASkyburnProtocolShipPawn::ApplyHullVisuals()
{
	if (CameraBoom && bShipCameraCaptured)
	{
		CameraBoom->TargetArmLength = NormalShipCameraArm;
		CameraBoom->SocketOffset = NormalShipCameraOffset;
		CameraBoom->CameraLagSpeed = NormalShipCameraLagSpeed;
	}
	if (CameraBoom && bChaseInitialized)
	{
		bShipCameraPreserveControl = true;
		bChaseInitialized = false;
	}
	bShipCameraCaptured = false;
	ApplyHullVisualsInternal();
	if (PawnBarrier)
	{
		const bool bSingleSkiff = ShipId == ESkyburnProtocolShipId::LoanSkiff && HullMesh && HullMesh->GetStaticMesh()
			&& (HullMesh->GetStaticMesh()->GetPathName() == TEXT("/Game/Art/Skiff/SM_LoanSkiff_C2.SM_LoanSkiff_C2") || SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh()));
		if (bSingleSkiff)
		{
			const FBox Local = HullMesh->GetStaticMesh()->GetBoundingBox();
			const FVector Scale = HullMesh->GetRelativeScale3D().GetAbs();
			// Tall vertical sides stop the character at the ship's perimeter, including its skids.
			PawnBarrier->AttachToComponent(Collision, FAttachmentTransformRules::KeepRelativeTransform);
			PawnBarrier->SetRelativeRotation(HullMesh->GetRelativeRotation());
			const FVector Center = Local.GetCenter() * HullMesh->GetRelativeScale3D();
			PawnBarrier->SetRelativeLocation(HullMesh->GetRelativeLocation() + HullMesh->GetRelativeRotation().RotateVector(Center));
			PawnBarrier->SetBoxExtent(FVector(Local.GetExtent().X * Scale.X, Local.GetExtent().Y * Scale.Y, 500.f));
			PawnBarrier->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		else
		{
			PawnBarrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	ApplyShipPawnCollision();
}

void ASkyburnProtocolShipPawn::BeginPlay()
{
	Super::BeginPlay();
	ApplyShipId(ShipId);
	ApplyHullVisuals();
	UpdateGearAnimation(0.f);
	ApplyShipPawnCollision();

	if (HasAuthority())
	{
		FHitResult GroundHit;
		if (TraceLandingSurface(GroundHit))
		{
			EnterLandedState(GroundHit);
		}
	}
}

void ASkyburnProtocolShipPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, ShipId);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, EngineStartupProgress);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bEnginesReady);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bEngineStarting);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bLanded);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bGearDown);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, Hull);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, MaxHull);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, Shield);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, MaxShield);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, ResearchRanks);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, StoredPilot);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, LastCombatWorldTime);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, BoostFraction);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bBoostLocked);
	DOREPLIFETIME(ASkyburnProtocolShipPawn, bHoverEngaged);
}

void ASkyburnProtocolShipPawn::OnRep_ShipId()
{
	ApplyShipId(ShipId);
}

void ASkyburnProtocolShipPawn::ApplyShipId(ESkyburnProtocolShipId InShipId)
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

void ASkyburnProtocolShipPawn::ApplyResearchRanks(int32 Weapons, int32 Shields, int32 Engines, int32 CargoRank)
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

void ASkyburnProtocolShipPawn::RefreshRuntimeStats(bool bWarmRestart)
{
	FSkyburnProtocolShipRow Fallback;
	Fallback.ShipId = ShipId;
	Fallback.DisplayName = FText::FromString(TEXT("Loan Skiff"));
	Fallback.MaxSpeed = 5200.f;
	Fallback.Acceleration = 3800.f;
	Fallback.BoostSpeed = 10000.f;
	Fallback.EngineStartupSeconds = 4.8f;
	Fallback.CargoSlots = 6;
	Fallback.Hull = 100.f;
	Fallback.Shield = 70.f;
	const FSkyburnProtocolShipRow* Row = &Fallback;

	if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
	{
		if (USkyburnProtocolDataCatalog* Catalog = GI->GetCatalog())
		{
			if (const FSkyburnProtocolShipRow* Found = Catalog->FindShip(ShipId))
			{
				Row = Found;
			}
		}
	}

	RuntimeStats = FSkyburnProtocolShipStats::Build(*Row, ResearchRanks, bWarmRestart);
	MaxHull = RuntimeStats.Hull;
	MaxShield = RuntimeStats.Shield;
	if (HasAuthority())
	{
		Hull = FMath::Clamp(Hull, 0.f, MaxHull);
		Shield = FMath::Clamp(Shield, 0.f, MaxShield);
	}
	if (ShipCargo)
	{
		ShipCargo->SetCargoCapacity(USkyburnProtocolInventoryConfig::ShipCargoFor(ShipId, Row->Tier));
	}
	if (Cargo)
	{
		Cargo->SetCapacity(USkyburnProtocolInventoryConfig::ShipStorageFor(ShipId, Row->Tier));
	}
	if (Movement)
	{
		Movement->MaxSpeed = RuntimeStats.MaxSpeed;
		Movement->Acceleration = RuntimeStats.Acceleration;
	}
}

void ASkyburnProtocolShipPawn::ApplyHullVisualsInternal()
{
	if (!HullMesh || !Collision)
	{
		return;
	}
	if (ShipId != ESkyburnProtocolShipId::LoanSkiff)
	{
		SkyburnC2Gear::Clear(this);
	}

	auto TryPart = [](const TCHAR* Token) -> UStaticMesh*
	{
		const FString Lod = FString::Printf(TEXT("/Game/Models/Ships/SM_LoanSkiff_%s_LOD0.SM_LoanSkiff_%s_LOD0"), Token, Token);
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *Lod, nullptr, LOAD_NoWarn | LOAD_Quiet)))
		{
			return Mesh;
		}
		const FString Path = FString::Printf(TEXT("/Game/Models/Ships/SM_LoanSkiff_%s.SM_LoanSkiff_%s"), Token, Token);
		return Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet));
	};
	if (ShipId == ESkyburnProtocolShipId::LoanSkiff)
	{
		if (UStaticMesh* SingleSkiff = SkyburnC2Gear::LoadHull())
		{
			HullMesh->SetStaticMesh(SingleSkiff);
			HullMesh->SetRelativeScale3D(FVector::OneVector);
			SkyburnC2Gear::Setup(this, HullMesh);
			SkyburnC2Gear::Apply(this, GearAlpha);
			if (CanopyMesh)  { CanopyMesh->SetVisibility(false);  CanopyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			if (EngineLMesh) { EngineLMesh->SetVisibility(false); EngineLMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			if (EngineRMesh) { EngineRMesh->SetVisibility(false); EngineRMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			if (GearMesh)    { GearMesh->SetVisibility(false);    GearMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
			if (GearNose)    { GearNose->SetVisibility(false); }
			if (GearLeft)    { GearLeft->SetVisibility(false); }
			if (GearRight)   { GearRight->SetVisibility(false); }
			bImportedHull = true;
			TArray<UPointLightComponent*> ExistingLights;
			GetComponents<UPointLightComponent>(ExistingLights);
			for (UPointLightComponent* OldL : ExistingLights)
			{
				if (OldL) { OldL->DestroyComponent(); }
			}
			const TCHAR* ThrusterSockets[] = { TEXT("Fan_FL"), TEXT("Fan_FR"), TEXT("Fan_ML"), TEXT("Fan_MR"), TEXT("Fan_RL"), TEXT("Fan_RR"), TEXT("Thruster_FL"), TEXT("Thruster_FR"), TEXT("Thruster_RL"), TEXT("Thruster_RR") };
			for (const TCHAR* Sock : ThrusterSockets)
			{
				if (HullMesh->DoesSocketExist(Sock))
				{
					UPointLightComponent* TL = NewObject<UPointLightComponent>(this);
					TL->ComponentTags.Add(TEXT("SkiffThrusterLight"));
					TL->SetLightColor(FLinearColor(0.18f, 0.88f, 1.0f));
					TL->SetIntensity(2400.f);
					TL->SetAttenuationRadius(420.f);
					TL->SetupAttachment(HullMesh, Sock);
					TL->RegisterComponent();
				}
			}
			const FBox WorldBounds = SkyburnProtocolMeshBounds(this);
			const FVector LocalExtent = GetActorTransform().InverseTransformVector(WorldBounds.GetExtent()).GetAbs();
			Collision->SetBoxExtent(FVector(FMath::Max(LocalExtent.X, 460.f), FMath::Max(LocalExtent.Y, 270.f), FMath::Max(LocalExtent.Z, 150.f)));
			if (InteractSphere) { InteractSphere->SetSphereRadius(WorldBounds.GetExtent().GetMax() + 240.f); }
			if (CameraBoom)
			{
				CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 360.f));
				CameraBoom->TargetArmLength = 2400.f;
				CameraBoom->SetRelativeRotation(FRotator(-12.f, 0.f, 0.f));
				CameraBoom->bDoCollisionTest = true;
				CameraBoom->ProbeSize = 35.f;
				CameraBoom->ProbeChannel = ECC_Camera;
			}
			// Root box stays for world flight collision; ignore pawns so the oversized box never pushes/floats the pilot.
			// HullMesh blocks pawns directly with complex-as-simple collision so the ship is solid and enterable.
			Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			if (UBodySetup* Body = SingleSkiff->GetBodySetup())
			{
				Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
			}
			HullMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			HullMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
			HullMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			HullMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			HullMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
			HullMesh->RecreatePhysicsState();
			return;
		}
		if (UStaticMesh* HullPart = TryPart(TEXT("Hull")))
		{
			HullMesh->SetStaticMesh(HullPart);
			HullMesh->SetRelativeScale3D(FVector::OneVector);
			auto Attach = [&](UStaticMeshComponent* Comp, const TCHAR* Token)
			{
				if (Comp)
				{
					if (UStaticMesh* Part = TryPart(Token))
					{
						Comp->SetStaticMesh(Part);
						Comp->SetVisibility(true);
						UE_LOG(LogTemp, Log, TEXT("SHIPMESH pawn %s=%s"), Token, *Part->GetName());
					}
				}
			};
			Attach(CanopyMesh, TEXT("Canopy"));
			Attach(EngineLMesh, TEXT("EngineL"));
			Attach(EngineRMesh, TEXT("EngineR"));
			Attach(GearMesh, TEXT("Gear"));
			bImportedHull = true;
			if (GearNose) { GearNose->SetVisibility(false); }
			if (GearLeft) { GearLeft->SetVisibility(false); }
			if (GearRight) { GearRight->SetVisibility(false); }
			SkyburnProtocolPaintLoanSkiff(HullMesh);
			SkyburnProtocolPaintLoanSkiff(CanopyMesh);
			SkyburnProtocolPaintLoanSkiff(EngineLMesh);
			SkyburnProtocolPaintLoanSkiff(EngineRMesh);
			SkyburnProtocolPaintLoanSkiff(GearMesh);
			SkyburnProtocolFitLoanSkiff(this, HullMesh, CanopyMesh, EngineLMesh);
			const FBox WorldBounds = SkyburnProtocolMeshBounds(this);
			const FVector LocalExtent = GetActorTransform().InverseTransformVector(WorldBounds.GetExtent()).GetAbs();
			Collision->SetBoxExtent(FVector(FMath::Max(LocalExtent.X, 180.f), FMath::Max(LocalExtent.Y, 90.f), FMath::Max(LocalExtent.Z, 50.f)));
			if (InteractSphere)
			{
				InteractSphere->SetSphereRadius(WorldBounds.GetExtent().GetMax() + 200.f);
			}
			if (CameraBoom)
			{
				const FVector TopCenter(WorldBounds.GetCenter().X, WorldBounds.GetCenter().Y, WorldBounds.Max.Z + 150.f);
				CameraBoom->SetWorldLocation(TopCenter);
				const float ShipLength = FMath::Max(WorldBounds.GetSize().X, WorldBounds.GetSize().Y);
				CameraBoom->TargetArmLength = FMath::Clamp(ShipLength * 2.5f, 2400.f, 3600.f); // chase cam 2-3 ship lengths behind
				CameraBoom->SetRelativeRotation(FRotator(-10.f, 180.f, 0.f));
				CameraBoom->bDoCollisionTest = true;
				CameraBoom->ProbeSize = 35.f;
				CameraBoom->ProbeChannel = ECC_Camera;
				UE_LOG(LogTemp, Log, TEXT("SHIPCAM arm=%.0f top=(%.0f,%.0f,%.0f)"), CameraBoom->TargetArmLength, TopCenter.X, TopCenter.Y, TopCenter.Z);
			}
			auto BlockCamera = [](UStaticMeshComponent* MeshComp)
			{
				if (!MeshComp)
				{
					return;
				}
				MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				MeshComp->SetCollisionResponseToAllChannels(ECR_Ignore);
				MeshComp->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
				MeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			};
			BlockCamera(HullMesh);
			BlockCamera(CanopyMesh);
			BlockCamera(EngineLMesh);
			BlockCamera(EngineRMesh);
			BlockCamera(GearMesh);

			// The root box is the bounds of the whole ship, so its top sits at the canopy height, above the deck.
			// Walking on it left the feet about 1 ft above the visible hull. Pawns now walk on the hull mesh itself
			// (triangle collision), and the box stays for flight physics against the world.
			Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			auto Walkable = [](UStaticMeshComponent* MeshComp)
			{
				if (!MeshComp)
				{
					return;
				}
				if (UStaticMesh* Asset = MeshComp->GetStaticMesh())
				{
					if (UBodySetup* Body = Asset->GetBodySetup())
					{
						Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
					}
				}
				MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				MeshComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			};
			Walkable(HullMesh);
			Walkable(CanopyMesh);
			Walkable(EngineLMesh);
			Walkable(EngineRMesh);
			UE_LOG(LogTemp, Log, TEXT("SHIPMESH pawn Hull=%s extent=(%.0f,%.0f,%.0f)"), *HullPart->GetName(), WorldBounds.GetExtent().X, WorldBounds.GetExtent().Y, WorldBounds.GetExtent().Z);
			return;
		}
	}

	switch (ShipId)
	{
	case ESkyburnProtocolShipId::Needlewake:
		HullMesh->SetRelativeScale3D(FVector(4.2f, 1.2f, 0.55f));
		Collision->SetBoxExtent(FVector(210.f, 60.f, 27.5f)); // match the placeholder hull
		break;
	case ESkyburnProtocolShipId::Holdfast:
		HullMesh->SetRelativeScale3D(FVector(4.4f, 2.4f, 1.15f));
		Collision->SetBoxExtent(FVector(220.f, 120.f, 57.5f)); // match the placeholder hull
		break;
	case ESkyburnProtocolShipId::Keelrunner:
		HullMesh->SetRelativeScale3D(FVector(3.8f, 1.9f, 0.85f));
		Collision->SetBoxExtent(FVector(190.f, 95.f, 42.5f)); // match the placeholder hull
		break;
	case ESkyburnProtocolShipId::LoanSkiff:
	default:
		HullMesh->SetRelativeScale3D(FVector(3.6f, 1.8f, 0.8f));
		Collision->SetBoxExtent(FVector(180.f, 90.f, 40.f)); // match the placeholder hull
		break;
	}
}

void ASkyburnProtocolShipPawn::SetOwnerController(AController* InController)
{
	OwningController = InController;
}

void ASkyburnProtocolShipPawn::Interact(APawn* InstigatorPawn)
{
	TryEnter(Cast<ASkyburnProtocolCharacter>(InstigatorPawn));
}

float ASkyburnProtocolShipPawn::GetInteractReach() const
{
	return InteractSphere ? InteractSphere->GetScaledSphereRadius() : 400.f;
}

FText ASkyburnProtocolShipPawn::GetInteractPrompt() const
{
	return FText::FromString(TEXT("Hold E Enter"));
}

bool ASkyburnProtocolShipPawn::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn != nullptr && StoredPilot == nullptr && Hull > 0.f;
}

bool ASkyburnProtocolShipPawn::TryEnter(ASkyburnProtocolCharacter* Character)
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

	if (bAbandonedFalling)
	{
		StopAbandonedFall(false);
	}
	bHoverEngaged = false;
	bBoostInput = false;
	bBoost = false;
	bChaseInitialized = false;
	if (bLanded)
	{
		SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	}
	APlayerController* BlendPC = Cast<APlayerController>(PC);
	AActor* PreviousView = BlendPC ? BlendPC->GetViewTarget() : nullptr;
	StoredPilot = Character;
	Character->SetActorHiddenInGame(true);
	Character->SetActorEnableCollision(false);
	Character->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Character->DisableInput(Cast<APlayerController>(PC));
	PC->Possess(this);
	if (BlendPC)
	{
		bChaseInitialized = false;
		bShipCameraPreserveControl = false;
		if (BlendPC->IsLocalController())
		{
			UpdateChaseCamera(0.f);
		}
		AActor* FromView = IsValid(PreviousView) ? PreviousView : Character;
		BlendPC->SetViewTarget(FromView);
		// Freeze the previous view before the pilot is moved into the ship.
		if (BlendPC->PlayerCameraManager)
		{
			BlendPC->PlayerCameraManager->SetLastFrameCameraCachePOV(BlendPC->PlayerCameraManager->GetCameraCacheView());
		}
		BlendPC->SetViewTargetWithBlend(this, ShipCameraBlendSeconds, VTBlend_Cubic, 0.f, true);
	}
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE enter"));

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bWarm = (Now - LastEngineStopTime) <= SkyburnProtocolShipTuning::WarmRestartWindowSeconds;
	RefreshRuntimeStats(bWarm);
	EngineStartupProgress = 0.f;
	bEnginesReady = false;
	bEngineStarting = false;
	bAtmosphereExitDone = false;
	bExtractNotified = false;
	AtmosphereHoldTime = 0.f;
	return true;
}

void ASkyburnProtocolShipPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// Reinitialize the smoothed camera on the next chase-camera update.
	if (bChaseInitialized)
	{
		ChaseSmoothedPivot = GetActorLocation() + FVector(0.f, 0.f, 100000.f);
	}
	OwningController = NewController;
	EnsureLocalWidgets();
}

void ASkyburnProtocolShipPawn::UnPossessed()
{
	bPrecision = false;
	bShipCameraFreeLook = false;
	ChaseOrbitYaw = 0.f;
	ChaseOrbitPitch = 0.f;
	ShipCameraAimAlpha = 0.f;
	bChaseInitialized = false;
	DestroyLocalWidgets();
	Super::UnPossessed();
}

void ASkyburnProtocolShipPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController());
	if (PC)
	{
		if (USkyburnProtocolInputConfig* Config = PC->GetInputConfig())
		{
			Config->EnsureReady(PC);
			if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
			{
				EIC->BindAction(Config->ShipMove, ETriggerEvent::Triggered, this, &ASkyburnProtocolShipPawn::Move);
				EIC->BindAction(Config->ShipMove, ETriggerEvent::Completed, this, &ASkyburnProtocolShipPawn::Move);
				EIC->BindAction(Config->ShipLook, ETriggerEvent::Triggered, this, &ASkyburnProtocolShipPawn::Look);
				EIC->BindAction(Config->ShipLift, ETriggerEvent::Triggered, this, &ASkyburnProtocolShipPawn::Lift);
				EIC->BindAction(Config->ShipLift, ETriggerEvent::Completed, this, &ASkyburnProtocolShipPawn::Lift);
				EIC->BindAction(Config->ShipBoost, ETriggerEvent::Started, this, &ASkyburnProtocolShipPawn::StartBoost);
				EIC->BindAction(Config->ShipBoost, ETriggerEvent::Completed, this, &ASkyburnProtocolShipPawn::StopBoost);
				EIC->BindAction(Config->ShipFire, ETriggerEvent::Started, this, &ASkyburnProtocolShipPawn::Fire);
				EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Started, this, &ASkyburnProtocolShipPawn::StartExitHold);
				EIC->BindAction(Config->ShipExitHold, ETriggerEvent::Completed, this, &ASkyburnProtocolShipPawn::StopExitHold);
				EIC->BindAction(Config->ShipBail, ETriggerEvent::Started, this, &ASkyburnProtocolShipPawn::StartEngineHold);
				EIC->BindAction(Config->ShipBail, ETriggerEvent::Completed, this, &ASkyburnProtocolShipPawn::StopEngineHold);
				EIC->BindAction(Config->TogglePerspective, ETriggerEvent::Started, this, &ASkyburnProtocolShipPawn::TogglePerspective);
			}
		}
	}

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &ASkyburnProtocolShipPawn::ToggleGear);
		PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASkyburnProtocolShipPawn::StartEngineHold);
		PlayerInputComponent->BindKey(EKeys::F, IE_Released, this, &ASkyburnProtocolShipPawn::StopEngineHold);
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASkyburnProtocolShipPawn::StartPrecision);
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ASkyburnProtocolShipPawn::StopPrecision);
		PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ASkyburnProtocolShipPawn::ToggleTablet);
		PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ASkyburnProtocolShipPawn::ToggleLandedHold);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASkyburnProtocolShipPawn::StartSeatSwitchHold);
	PlayerInputComponent->BindKey(EKeys::R, IE_Released, this, &ASkyburnProtocolShipPawn::StopSeatSwitchHold);
		PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ASkyburnProtocolShipPawn::DivePressed);
		PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &ASkyburnProtocolShipPawn::DiveReleased);
		PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ASkyburnProtocolShipPawn::DivePressed);
		PlayerInputComponent->BindKey(EKeys::C, IE_Released, this, &ASkyburnProtocolShipPawn::DiveReleased);
	}
}

void ASkyburnProtocolShipPawn::Move(const FInputActionValue& Value)
{
	MoveAxis = Value.Get<FVector2D>();
}

void ASkyburnProtocolShipPawn::Look(const FInputActionValue& Value)
{
	if (bTabletOpen || (LocalStarMap && LocalStarMap->IsOpen()))
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	const float Scale = bPrecision ? 0.35f : 1.f;
	float Sensitivity = 0.35f;
	if (const ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		Sensitivity = PC->GetMouseSensitivity();
	}
	APlayerController* Player = Cast<APlayerController>(GetController());
	const bool bFree = Player && (Player->IsInputKeyDown(EKeys::LeftAlt) || Player->IsInputKeyDown(EKeys::RightAlt));
	if (bFree)
	{
		bShipCameraFreeLook = true;
		// Capture the same input conversion as normal mouse look, without changing steering.
		const FRotator Pending = Player->RotationInput;
		Player->AddYawInput(Axis.X * Scale * Sensitivity * ShipCameraFreeLookSensitivity);
		Player->AddPitchInput(Axis.Y * Scale * Sensitivity * 0.85f * ShipCameraFreeLookSensitivity);
		const FRotator Delta = Player->RotationInput - Pending;
		Player->RotationInput = Pending;
		ChaseOrbitYaw = FRotator::NormalizeAxis(ChaseOrbitYaw + Delta.Yaw);
		const float BasePitch = FRotator::NormalizeAxis(Player->GetControlRotation().Pitch);
		ChaseOrbitPitch = FMath::Clamp(BasePitch + ChaseOrbitPitch + Delta.Pitch, ShipCameraMinPitch, ShipCameraMaxPitch) - BasePitch;
		ChaseIdleSeconds = 0.f;
		return;
	}
	AddControllerYawInput(Axis.X * Scale * Sensitivity);
	AddControllerPitchInput(Axis.Y * Scale * Sensitivity * 0.85f);
}

void ASkyburnProtocolShipPawn::RefreshShipCameraInteriors()
{
	UWorld* World = GetWorld();
	if (!World) return;
	HangarCameraRegions.Reset();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == this) continue;

		if (Actor->ActorHasTag(TEXT("Haven_HangarInterior")) || Actor->ActorHasTag(TEXT("Haven_Interior")))
		{
			if (UBoxComponent* Box = Actor->FindComponentByClass<UBoxComponent>())
			{
				FHangarCameraRegion Region;
				Region.Transform = Box->GetComponentTransform();
				Region.Extent = Box->GetUnscaledBoxExtent();
				Region.bRound = Actor->ActorHasTag(TEXT("Haven_HangarInterior"));
				HangarCameraRegions.Add(Region);
			}
			else
			{
				FVector Origin, Extent;
				Actor->GetActorBounds(false, Origin, Extent);
				FHangarCameraRegion Region;
				Region.Transform = FTransform(Origin);
				Region.Extent = Extent;
				HangarCameraRegions.Add(Region);
			}
		}

		if (Actor->IsA<APawn>()) continue;
		AStaticMeshActor* MeshActor = Cast<AStaticMeshActor>(Actor);
		if (!MeshActor && !Actor->ActorHasTag(TEXT("Haven_HangarShell"))) continue;

		TArray<UStaticMeshComponent*> Components;
		Actor->GetComponents<UStaticMeshComponent>(Components);
		for (UStaticMeshComponent* Component : Components)
		{
			UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
			if (!Mesh) continue;
			const FString Name = Mesh->GetName();
			const FBox Bounds = Component->Bounds.GetBox();

			// The hangar roof is normally more than 15 m above a landed ship.
			// Each built dome therefore has its own interior region, derived from its geometry.
			if (Name == TEXT("SM_Hangar_CenterRing"))
			{
				const FVector Scale = Component->GetComponentScale().GetAbs();
				FHangarCameraRegion Region;
				const double Bottom = Bounds.Max.Z - 3450.0 * Scale.Z;
				const double Top = Bounds.Max.Z + 50.0;
				Region.Transform = FTransform(FVector(Component->GetComponentLocation().X, Component->GetComponentLocation().Y, (Bottom + Top) * .5));
				Region.Extent = FVector(6000.0 * Scale.X, 6000.0 * Scale.Y, (Top - Bottom) * .5);
				Region.bRound = true;
				HangarCameraRegions.Add(Region);
			}
			else if (Name == TEXT("SM_Hangar_ContinuousPlinth"))
			{
				const FVector Scale = Component->GetComponentScale().GetAbs();
				FHangarCameraRegion Region;
				const double Floor = Bounds.Max.Z;
				const double Bottom = Floor - 150.0;
				const double Top = Floor + 3350.0 * Scale.Z;
				Region.Transform = FTransform(FVector(Bounds.GetCenter().X, Bounds.GetCenter().Y, (Bottom + Top) * .5));
				Region.Extent = FVector(Component->Bounds.BoxExtent.X * (6000.0 / 6550.0),
					Component->Bounds.BoxExtent.Y * (6000.0 / 6550.0), (Top - Bottom) * .5);
				Region.bRound = true;
				HangarCameraRegions.Add(Region);
			}

			const bool bShell = Actor->ActorHasTag(TEXT("Haven_HangarShell")) ||
				(Name.StartsWith(TEXT("SM_Hangar_")) &&
				 (Name.Contains(TEXT("Roof")) || Name.Contains(TEXT("WallPanel")) ||
				  Name.Contains(TEXT("WallWindow")) || Name.Contains(TEXT("CenterRing")) ||
				  Name.Contains(TEXT("Door")) || Name.Contains(TEXT("Shell")) ||
				  Name.Contains(TEXT("Dome"))));
			if (bShell)
			{
				if (Component->GetCollisionEnabled() == ECollisionEnabled::NoCollision ||
					Component->GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly)
				{
					Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				}
				if (Component->GetCollisionResponseToChannel(ECC_Camera) != ECR_Block)
				{
					Component->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
				}
			}
		}
	}
}

namespace
{
	struct FSkyburnArmAccess : public USpringArmComponent
	{
		static void Refresh(USpringArmComponent* Arm, bool bTrace, bool bLag, bool bRotationLag, float DeltaSeconds)
		{
			void (USpringArmComponent::*Fn)(bool, bool, bool, float) = &FSkyburnArmAccess::UpdateDesiredArmLocation;
			(Arm->*Fn)(bTrace, bLag, bRotationLag, DeltaSeconds);
		}
	};
}

FVector ASkyburnProtocolShipPawn::GetHullCameraPivot() const
{
	if (HullMesh && HullMesh->GetStaticMesh())
	{
		const FBox LocalBox = HullMesh->GetStaticMesh()->GetBoundingBox();
		const FVector Center = HullMesh->GetRelativeTransform().TransformPosition(LocalBox.GetCenter());
		return Center + FVector(0.f, 0.f, 60.f);
	}
	return FVector(0.f, 0.f, 200.f);
}

void ASkyburnProtocolShipPawn::UpdateChaseCamera(float DeltaSeconds)
{
	if (!CameraBoom || !IsLocallyControlled())
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World) return;

	const double Now = World->GetTimeSeconds();
	if (Now >= NextHangarCameraScan)
	{
		RefreshShipCameraInteriors();
		NextHangarCameraScan = Now + 5.0;
	}

	bool bEnclosed = false;
	const FVector Location = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShipCameraEnclosure), true, this);
	if (StoredPilot) Params.AddIgnoredActor(StoredPilot);
	TArray<FHitResult> Hits;
	World->LineTraceMultiByChannel(Hits, Location, Location + FVector(0.f, 0.f, 1500.f), ECC_Camera, Params);
	for (const FHitResult& Hit : Hits)
	{
		if (Hit.bBlockingHit && Hit.GetActor() && !Hit.GetActor()->IsA<APawn>())
		{
			bEnclosed = true;
			break;
		}
	}

	if (!bEnclosed)
	{
		for (const FHangarCameraRegion& Region : HangarCameraRegions)
		{
			const FVector Local = Region.Transform.InverseTransformPosition(Location);
			const double X = FMath::Abs(Local.X) / FMath::Max(1.0, Region.Extent.X);
			const double Y = FMath::Abs(Local.Y) / FMath::Max(1.0, Region.Extent.Y);
			const double Z = FMath::Abs(Local.Z) / FMath::Max(1.0, Region.Extent.Z);
			if (Z <= 1.0 && (Region.bRound ? X * X + Y * Y <= 1.0 : X <= 1.0 && Y <= 1.0))
			{
				bEnclosed = true;
				break;
			}
		}
	}

	const float Target = bEnclosed ? 1.f : 0.f;
	if (!bEnclosedCameraInitialized)
	{
		ShipEnclosure = Target;
		bEnclosedCameraInitialized = true;
	}
	else
	{
		ShipEnclosure = FMath::FInterpConstantTo(ShipEnclosure, Target, DeltaSeconds, 1.25f);
	}
	const float Alpha = ShipEnclosure * ShipEnclosure * (3.f - 2.f * ShipEnclosure);

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	ChaseIdleSeconds += DeltaSeconds;
	APlayerController* Player = Cast<APlayerController>(GetController());
	if (!bChaseInitialized)
	{
		ChasePivotOffset = GetHullCameraPivot();
		ChaseOrbitYaw = 0.f;
		ChaseOrbitPitch = 0.f;
		ShipCameraAimAlpha = 0.f;
		bShipCameraFreeLook = false;
		CameraBoom->SetUsingAbsoluteLocation(true);
		CameraBoom->SetUsingAbsoluteRotation(true);
		if (Controller && !bShipCameraPreserveControl)
		{
			Controller->SetControlRotation(FRotator(ShipCameraInitialPitch, GetActorRotation().Yaw, 0.f));
		}
		bShipCameraPreserveControl = false;
		const FRotator Initial = Controller ? FRotator(FRotator::NormalizeAxis(Controller->GetControlRotation().Pitch), Controller->GetControlRotation().Yaw, 0.f) : FRotator(ShipCameraInitialPitch, GetActorRotation().Yaw, 0.f);
		CameraBoom->SetWorldLocationAndRotation(GetActorLocation() + FRotator(0.f, GetActorRotation().Yaw, 0.f).RotateVector(ChasePivotOffset), Initial);
		if (FollowCamera)
		{
			FollowCamera->SetFieldOfView(ShipCameraBaseFOV);
			FollowCamera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
		}
		CameraBoom->TargetArmLength = ShipCameraArmLength;
		CameraBoom->SocketOffset = ShipCameraSocketOffset;
		CameraBoom->AddTickPrerequisiteActor(this);
		CameraBoom->bDoCollisionTest = true;
		bChaseInitialized = true;
		// Reset the spring arm's smoothing at the initial position.
		CameraBoom->bUsePawnControlRotation = true;
		FSkyburnArmAccess::Refresh(CameraBoom, true, false, false, 0.f);
	}

	const bool bFree = Player && (Player->IsInputKeyDown(EKeys::LeftAlt) || Player->IsInputKeyDown(EKeys::RightAlt));
	bShipCameraFreeLook = bFree;
	if (!bFree)
	{
		const float Ease = 1.f - FMath::Exp(-12.f * DeltaSeconds);
		ChaseOrbitYaw = FMath::Lerp(ChaseOrbitYaw, 0.f, Ease);
		ChaseOrbitPitch = FMath::Lerp(ChaseOrbitPitch, 0.f, Ease);
		if (FMath::Abs(ChaseOrbitYaw) < 0.02f && FMath::Abs(ChaseOrbitPitch) < 0.02f)
		{
			ChaseOrbitYaw = 0.f;
			ChaseOrbitPitch = 0.f;
		}
	}

	const bool bAiming = Player && !bTabletOpen && !(LocalStarMap && LocalStarMap->IsOpen())
		&& Player->IsInputKeyDown(EKeys::RightMouseButton);
	ShipCameraAimAlpha = FMath::FInterpTo(ShipCameraAimAlpha, bAiming ? 1.f : 0.f, DeltaSeconds, 10.f);

	NormalShipCameraArm = ShipCameraArmLength;
	NormalShipCameraOffset = ShipCameraSocketOffset;
	const float IndoorArm = ShipCameraArmLength * ShipCameraEnclosedArmScale;
	float Arm = FMath::Lerp(NormalShipCameraArm, IndoorArm, Alpha);
	FVector Offset = FMath::Lerp(NormalShipCameraOffset, ShipCameraEnclosedSocketOffset, Alpha);
	const float Zoom = FMath::Lerp(1.f, ShipCameraAimScale, ShipCameraAimAlpha);
	Arm *= Zoom;
	Offset.X *= Zoom;
	Offset.Y *= Zoom;
	// Keep the zoomed camera slightly higher so the hull stays below the crosshair.
	Offset.Z *= FMath::Lerp(1.f, FMath::Min(1.f, ShipCameraAimScale + 0.15f), ShipCameraAimAlpha);

	ChasePivotOffset = GetHullCameraPivot();
	const FVector Pivot = GetActorLocation() + FRotator(0.f, GetActorRotation().Yaw, 0.f).RotateVector(ChasePivotOffset);

	FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(SkyburnShipCameraGround), false, this);
	if (StoredPilot) GroundParams.AddIgnoredActor(StoredPilot);
	auto CameraAt = [&](const FRotator& Rot)
	{
		return Pivot + Rot.RotateVector(FVector(-Arm, 0.f, 0.f) + Offset);
	};
	auto AboveGround = [&](const FRotator& Rot)
	{
		if (!World) return true;
		const FVector Pos = CameraAt(Rot);
		const float Top = FMath::Max(Pivot.Z, Pos.Z) + 50.f;
		const FVector Start(Pos.X, Pos.Y, Top);
		const FVector End(Pos.X, Pos.Y, Pos.Z - ShipCameraGroundClearance);
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, GroundParams) && Hit.bBlockingHit)
		{
			return Pos.Z >= Hit.ImpactPoint.Z + ShipCameraGroundClearance;
		}
		if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldDynamic, GroundParams) && Hit.bBlockingHit && !Cast<APawn>(Hit.GetActor()))
		{
			return Pos.Z >= Hit.ImpactPoint.Z + ShipCameraGroundClearance;
		}
		return true;
	};
	auto SafeRotation = [&](FRotator Rot)
	{
		Rot.Roll = 0.f;
		Rot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch), ShipCameraMinPitch, ShipCameraMaxPitch);
		while (Rot.Pitch > ShipCameraMinPitch && !AboveGround(Rot))
		{
			Rot.Pitch = FMath::Max(ShipCameraMinPitch, static_cast<float>(Rot.Pitch) - 2.f);
		}
		return Rot;
	};

	FRotator Control = Controller ? Controller->GetControlRotation() : GetActorRotation();
	Control = SafeRotation(Control);
	if (Controller)
	{
		Controller->SetControlRotation(Control);
	}
	const bool bOrbiting = bFree || !FMath::IsNearlyZero(ChaseOrbitYaw) || !FMath::IsNearlyZero(ChaseOrbitPitch);
	FRotator View = Control;
	if (bOrbiting)
	{
		View.Yaw = FRotator::NormalizeAxis(Control.Yaw + ChaseOrbitYaw);
		View.Pitch = Control.Pitch + ChaseOrbitPitch;
	}
	View = SafeRotation(View);
	if (bOrbiting)
	{
		ChaseOrbitPitch = static_cast<float>(View.Pitch - Control.Pitch);
	}

	CameraBoom->SetWorldLocationAndRotation(Pivot, View);
	CameraBoom->bUsePawnControlRotation = !bOrbiting;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->TargetArmLength = Arm;
	CameraBoom->TargetOffset = FVector::ZeroVector;
	CameraBoom->SocketOffset = Offset;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraLagSpeed = FMath::Lerp(ChasePositionLagSpeed, FMath::Max(ChasePositionLagSpeed, 12.f), Alpha);
	CameraBoom->CameraRotationLagSpeed = ChaseRotationLagSpeed;
	CameraBoom->CameraLagMaxDistance = FMath::Max(100.f, Arm * 0.28f);
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 35.f;
	CameraBoom->ProbeChannel = ECC_Camera;
	if (FollowCamera)
	{
		FollowCamera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	}
}

void ASkyburnProtocolShipPawn::Lift(const FInputActionValue& Value)
{
	LiftAxis = Value.Get<float>();
}

void ASkyburnProtocolShipPawn::StartBoost()
{
	if (ActiveSeatIndex == 0)
	{
		bBoostInput = true;
		bBoost = !bBoostLocked && BoostFraction > 0.f;
	}
}
void ASkyburnProtocolShipPawn::StopBoost()
{
	bBoostInput = false;
	bBoost = false;
}

void ASkyburnProtocolShipPawn::UpdateBoostPool(float DeltaSeconds)
{
	if (bTestInputOverride)
	{
		bBoostInput = bTestBoost;
	}
	if (!StoredPilot || ActiveSeatIndex != 0)
	{
		bBoostInput = false;
	}

	if (bBoostInput && !bBoostLocked && BoostFraction > 0.f)
	{
		const float Duration = FMath::Max(0.1f, BoostDurationSeconds);
		const float Used = FMath::Min(DeltaSeconds, BoostFraction * Duration);
		BoostFraction = FMath::Max(0.f, BoostFraction - Used / Duration);
		BoostTimeSinceUse = DeltaSeconds - Used;
		if (BoostFraction <= KINDA_SMALL_NUMBER)
		{
			BoostFraction = 0.f;
			bBoostLocked = true;
		}
	}
	else
	{
		const float Previous = BoostTimeSinceUse;
		BoostTimeSinceUse += DeltaSeconds;
		const float RegenDelta = FMath::Max(0.f, BoostTimeSinceUse - FMath::Max(Previous, BoostRegenDelaySeconds));
		BoostFraction = FMath::Min(1.f, BoostFraction + RegenDelta / FMath::Max(0.1f, BoostRegenSeconds));
		if (bBoostLocked && BoostFraction + KINDA_SMALL_NUMBER >= BoostRestartFraction)
		{
			bBoostLocked = false;
		}
	}
	bBoost = bBoostInput && !bBoostLocked && BoostFraction > 0.f && StoredPilot && ActiveSeatIndex == 0;
	BoostCooldownRemaining = 0.f;
}
void ASkyburnProtocolShipPawn::StartPrecision() { bPrecision = true; }
void ASkyburnProtocolShipPawn::StopPrecision() { bPrecision = false; }
void ASkyburnProtocolShipPawn::StartEngineHold() { bEngineHold = true; }
void ASkyburnProtocolShipPawn::StopEngineHold() { bEngineHold = false; }
void ASkyburnProtocolShipPawn::DivePressed() { DiveAxis = -1.f; }
void ASkyburnProtocolShipPawn::DiveReleased() { DiveAxis = 0.f; }

void ASkyburnProtocolShipPawn::Fire()
{
	ServerFire();
}

void ASkyburnProtocolShipPawn::ServerFire_Implementation()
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
	MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Fire), static_cast<uint8>(ESkyburnProtocolFX::Muzzle), Start);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolShipFire), true, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AActor* Target = Hit.GetActor())
		{
			float Damage = RuntimeStats.WeaponDamage;
			if (Cast<ASkyburnProtocolCharacter>(Target) || Cast<ARaiderCharacter>(Target))
			{
				Damage = FMath::Max(3.f, RuntimeStats.WeaponDamage * 0.22f);
			}
			if (ASkyburnProtocolShipPawn* OtherShip = Cast<ASkyburnProtocolShipPawn>(Target))
			{
				OtherShip->ApplyShipDamage(Damage, this);
			}
			else
			{
				USkyburnProtocolCombatLibrary::ApplyZonedDamage(Target, Damage, ESkyburnProtocolHitZone::Chest, this);
			}
		}
	}
}

void ASkyburnProtocolShipPawn::StartExitHold()
{
	bExitHolding = true;
}

void ASkyburnProtocolShipPawn::StopExitHold()
{
	bExitHolding = false;
	ExitHoldTime = 0.f;
}

void ASkyburnProtocolShipPawn::Bail()
{
	ServerBail();
}

void ASkyburnProtocolShipPawn::ServerBail_Implementation()
{
	RequestExit(true);
}

void ASkyburnProtocolShipPawn::FinishExit()
{
	ServerFinishExit();
}

void ASkyburnProtocolShipPawn::ServerFinishExit_Implementation()
{
	RequestExit(!bLanded);
}

void ASkyburnProtocolShipPawn::ToggleGear()
{
	ServerToggleGear();
}

void ASkyburnProtocolShipPawn::ServerToggleGear_Implementation()
{
	if (bTestInputOverride)
	{
		MoveAxis = FVector2D(TestRight, TestForward);
		LiftAxis = TestLift;
		bBoostInput = bTestBoost;
		bBoost = bBoostInput && !bBoostLocked && BoostFraction > 0.f && ActiveSeatIndex == 0 && StoredPilot;
	}

	if (bLanded)
	{
		return;
	}
	if (HullMesh && SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh()))
	{
		bManualGearExtended = !bGearDown;
		bGearDown = bManualGearExtended;
		MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Interact), static_cast<uint8>(ESkyburnProtocolFX::Sparks), GetActorLocation());
		return;
	}
	bGearDown = !bGearDown;
	MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Interact), static_cast<uint8>(ESkyburnProtocolFX::Sparks), GetActorLocation());
}

void ASkyburnProtocolShipPawn::CloseTablet()
{
	if (!bTabletOpen)
	{
		return;
	}
	bTabletOpen = false;
	if (TabletWidget)
	{
		TabletWidget->RemoveFromParent();
	}
}

void ASkyburnProtocolShipPawn::ToggleTablet()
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

	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController()))
	{
		PC->SetMenuCursorVisible(bTabletOpen);
	}
}

void ASkyburnProtocolShipPawn::ToggleLandedHold()
{
	if (!bLanded)
	{
		ToggleHover();
		return;
	}
	bHoldOpen = !bHoldOpen;
	if (!bTabletOpen)
	{
		ToggleTablet();
	}
}

void ASkyburnProtocolShipPawn::StowCargo()
{
	if (bLanded)
	{
		ServerStowCargo();
	}
}

void ASkyburnProtocolShipPawn::ServerStowCargo_Implementation()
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

	const TArray<FSkyburnProtocolItemStack> Items = Pack->GetBackpack();
	for (const FSkyburnProtocolItemStack& Stack : Items)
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

FVector ASkyburnProtocolShipPawn::FindExitSpot(const AActor* Pilot, const TCHAR*& OutWhere) const
{
	const FVector Base = GetActorLocation();
	// The hull's length runs along the actor right vector (tail = +right, nose/cockpit = -right).
	// Its width runs along the actor forward vector.
	const FVector Side = GetActorForwardVector().GetSafeNormal2D();
	const FVector Nose = -GetActorRightVector().GetSafeNormal2D();
	const FVector Tail = -Nose;
	const float SideDist = 520.f;
	struct FCandidate { FVector Offset; const TCHAR* Name; };
	const FCandidate Candidates[] = {
		{ -Side * SideDist + Nose * 220.f, TEXT("left-cockpit") },
		{ Side * SideDist + Nose * 220.f, TEXT("right-cockpit") },
		{ Tail * 900.f, TEXT("rear") },
		{ -Side * SideDist, TEXT("left") },
		{ Side * SideDist, TEXT("right") },
	};
	UWorld* World = GetWorld();
	for (const FCandidate& C : Candidates)
	{
		FVector Loc = Base + C.Offset;
		if (!World)
		{
			OutWhere = C.Name;
			return Loc + FVector(0.f, 0.f, 40.f);
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolExitSpot), false, this);
		if (Pilot)
		{
			Params.AddIgnoredActor(Pilot);
		}
		FHitResult Ground;
		const FVector Start = Loc + FVector(0.f, 0.f, 300.f);
		const FVector End = Loc - FVector(0.f, 0.f, 1200.f);
		if (World->LineTraceSingleByChannel(Ground, Start, End, ECC_WorldStatic, Params) && Ground.bBlockingHit)
		{
			Loc.Z = Ground.ImpactPoint.Z + 92.f;
		}
		else
		{
			Loc.Z = Base.Z + 40.f;
		}
		// Reject spots that are on top of the hull or inside geometry.
		if (Ground.bBlockingHit && Ground.GetActor() == this)
		{
			continue;
		}
		const FCollisionShape Capsule = FCollisionShape::MakeCapsule(42.f, 88.f);
		if (World->OverlapBlockingTestByChannel(Loc, FQuat::Identity, ECC_Pawn, Capsule, Params))
		{
			continue;
		}
		OutWhere = C.Name;
		return Loc;
	}
	OutWhere = TEXT("top");
	return Base + FVector(0.f, 0.f, 420.f);
}

void ASkyburnProtocolShipPawn::UpdateFlipRecovery(float DeltaSeconds)
{
	const float UpZ = GetActorUpVector().Z;
	const bool bFlipped = UpZ < 0.15f; // on its side or upside down
	const bool bSlow = bLanded || FlightVelocity.Size() < 600.f;
	if (!bFlipped || !bSlow || !StoredPilot)
	{
		if (!bFlipped)
		{
			FlipRockCount = 0;
			FlipRockRoll = 0.f;
			FlippedSeconds = 0.f;
			LastRockDir = 0;
		}
		return;
	}
	FlippedSeconds += DeltaSeconds;
	const int32 Dir = MoveAxis.X > 0.3f ? 1 : (MoveAxis.X < -0.3f ? -1 : 0);
	if (Dir != 0 && Dir != LastRockDir)
	{
		FlipRockCount++;
		FlipRockSign = static_cast<float>(Dir);
		FlipRockRoll += FlipRockSign * (12.f + 6.f * FlipRockCount);
		UE_LOG(LogTemp, Log, TEXT("SHIPFLIP rock=%d roll=%.0f upZ=%.2f"), FlipRockCount, FlipRockRoll, UpZ);
	}
	LastRockDir = Dir;
	FlipRockRoll = FMath::FInterpTo(FlipRockRoll, 0.f, DeltaSeconds, 2.5f);
	FRotator Rot = GetActorRotation();
	const bool bAssist = FlipRockCount >= 2 || FlippedSeconds > 4.f;
	if (bAssist)
	{
		// Gentle self-righting: roll and pitch ease back to upright, keeping the heading.
		const FRotator Upright(0.f, Rot.Yaw, 0.f);
		Rot = FMath::RInterpTo(Rot, Upright, DeltaSeconds, FlipRockCount >= 2 ? 1.6f : 0.8f);
	}
	Rot.Roll += FlipRockRoll * DeltaSeconds * 3.f;
	SetActorRotation(Rot);
}

void ASkyburnProtocolShipPawn::RequestExit(bool bBail)
{
	if (!HasAuthority())
	{
		return;
	}

	AController* PC = GetController();
	ASkyburnProtocolCharacter* Pilot = StoredPilot.Get();
	if (!PC || !Pilot)
	{
		return;
	}

	// Exit beside the ship: left side by the cockpit, then the other side, then rear, top only last.
	const TCHAR* ExitWhere = TEXT("none");
	FVector ExitLoc = FVector::ZeroVector;
	if (!bLanded)
	{
		// Bail where the ship is, rather than snapping the pilot onto ground below.
		const FVector Base = GetActorLocation();
		FCollisionQueryParams AirParams(SCENE_QUERY_STAT(SkyburnAirExit), false, this);
		AirParams.AddIgnoredActor(Pilot);
		const FVector Side = GetActorForwardVector().GetSafeNormal2D();
		const FVector Tail = GetActorRightVector().GetSafeNormal2D();
		const float ShipRadius = Collision ? FMath::Max(Collision->GetScaledBoxExtent().X, Collision->GetScaledBoxExtent().Y) : 500.f;
		const FVector Offsets[] = {
			-Tail * (ShipRadius + 160.f) + Side * (ShipRadius + 160.f),
			Side * (ShipRadius + 160.f) - Tail * 150.f,
			-Side * (ShipRadius + 160.f) - Tail * 150.f,
			Side * (ShipRadius + 160.f),
			-Side * (ShipRadius + 160.f),
			FVector(0.f, 0.f, 450.f)
		};
		ExitWhere = TEXT("air-top");
		ExitLoc = Base + FVector(0.f, 0.f, 450.f);
		const float HalfHeight = Pilot->GetCapsuleComponent() ? Pilot->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
		for (int32 i = 0; i < UE_ARRAY_COUNT(Offsets); ++i)
		{
			FVector Candidate = Base + Offsets[i];
			float Floor = 0.f;
			if (HullMesh && HullMesh->GetStaticMesh())
			{
				Floor = SkyburnProtocolMeshBounds(this).Min.Z;
			}
			else
			{
				Floor = Base.Z - (Collision ? Collision->GetScaledBoxExtent().Z : 50.f);
			}
			// Put the pilot's feet at the ship's underside so the fall matches the ship's height.
			Candidate.Z = Floor + HalfHeight + 2.f + (i == UE_ARRAY_COUNT(Offsets) - 1 ? 450.f : 0.f);
			FHitResult Ground;
			if (GetWorld()->LineTraceSingleByChannel(Ground, Candidate + FVector(0.f, 0.f, 300.f), Candidate - FVector(0.f, 0.f, HalfHeight), ECC_WorldStatic, AirParams)
				&& Ground.bBlockingHit && Ground.ImpactPoint.Z > Candidate.Z - HalfHeight)
			{
				Candidate.Z = Ground.ImpactPoint.Z + HalfHeight + 2.f;
			}
			if (!GetWorld()->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Pawn, Pilot->GetCapsuleComponent()->GetCollisionShape(), AirParams))
			{
				ExitLoc = Candidate;
				ExitWhere = i == UE_ARRAY_COUNT(Offsets) - 1 ? TEXT("air-top") : TEXT("air-side");
				break;
			}
		}
	}
	else
	{
		ExitLoc = FindExitSpot(Pilot, ExitWhere);
	}
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE exit spot=%s bail=%d landed=%d"), ExitWhere, bBail ? 1 : 0, bLanded ? 1 : 0);

	Pilot->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Pilot->SetActorLocation(ExitLoc);
	Pilot->SetActorHiddenInGame(false);
	Pilot->SetActorEnableCollision(true);
	APlayerController* BlendPC = Cast<APlayerController>(PC);
	AActor* PreviousView = BlendPC ? BlendPC->GetViewTarget() : nullptr;
	PC->Possess(Pilot);
	Pilot->EnableInput(BlendPC);
	if (BlendPC)
	{
		AActor* FromView = IsValid(PreviousView) ? PreviousView : this;
		BlendPC->SetViewTarget(FromView);
		if (BlendPC->PlayerCameraManager)
		{
			BlendPC->PlayerCameraManager->SetLastFrameCameraCachePOV(BlendPC->PlayerCameraManager->GetCameraCacheView());
		}
		BlendPC->SetViewTargetWithBlend(Pilot, ShipCameraBlendSeconds, VTBlend_Cubic, 0.f, true);
	}
	if (bBail || !bLanded)
	{
		if (UCharacterMovementComponent* Move = Pilot->GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			Move->SetMovementMode(MOVE_Falling);
			Pilot->BeginFallTracking(Pilot->GetActorLocation().Z);
		}
		const FRotator Face(0.f, GetActorRotation().Yaw, 0.f);
		Pilot->SetActorRotation(Face);
		PC->SetControlRotation(Face);
		UE_LOG(LogTemp, Log, TEXT("SHIPSTATE bail falling"));
	}
	StoredPilot = nullptr;
	bBoostInput = false;
	bBoost = false;
	bTestInputOverride = false;
	bTestBoost = false;
	MoveAxis = FVector2D::ZeroVector;
	LiftAxis = 0.f;
	DiveAxis = 0.f;

	if (!bLanded)
	{
		if (bHoverEngaged)
		{
			FlightVelocity = FVector::ZeroVector;
			UE_LOG(LogTemp, Log, TEXT("SHIPSTATE abandoned hover %s"), *GetActorLocation().ToCompactString());
		}
		else
		{
			StartAbandonedFall();
		}
	}

	bEnginesReady = false;
	bEngineStarting = false;
	EngineStartupProgress = 0.f;
	LastEngineStopTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	bExitHolding = false;
	ExitHoldTime = 0.f;
}

void ASkyburnProtocolShipPawn::ServerSetFlightInput_Implementation(FVector2D InMove, float InLift, bool bInBoost, bool bInPrecision, bool bInEngineHold)
{
	MoveAxis = InMove;
	LiftAxis = InLift;
	bBoostInput = bInBoost;
	bBoost = bInBoost && !bBoostLocked && BoostFraction > 0.f;
	bPrecision = bInPrecision;
	bEngineHold = bInEngineHold;
}

void ASkyburnProtocolShipPawn::SendLocalInput()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	const float CombinedLift = FMath::Clamp(LiftAxis + DiveAxis, -1.f, 1.f);
	if (!HasAuthority())
	{
		ServerSetFlightInput(MoveAxis, CombinedLift, bBoostInput, bPrecision, bEngineHold);
	}
	else
	{
		LiftAxis = CombinedLift;
		// Engine startup is F only.
	}
}

void ASkyburnProtocolShipPawn::PollFallbackKeys()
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
	if (PC->IsInputKeyDown(EKeys::F))
	{
		if (!bEnginesReady)
		{
			bEngineHold = true;
		}
	}
	// Keep throttle alive if Enhanced Input drops the held axis while the key is still down.
	float FallbackY = 0.f;
	float FallbackX = 0.f;
	if (PC->IsInputKeyDown(EKeys::W)) { FallbackY += 1.f; }
	if (PC->IsInputKeyDown(EKeys::S)) { FallbackY -= 1.f; }
	if (PC->IsInputKeyDown(EKeys::D)) { FallbackX += 1.f; }
	if (PC->IsInputKeyDown(EKeys::A)) { FallbackX -= 1.f; }
	if (!FMath::IsNearlyZero(FallbackY) || !FMath::IsNearlyZero(FallbackX))
	{
		MoveAxis = FVector2D(FallbackX, FallbackY);
	}

	if (bLanded && PC->WasInputKeyJustPressed(EKeys::F))
	{
		StowCargo();
	}
}

bool ASkyburnProtocolShipPawn::TraceLandingSurface(FHitResult& OutHit) const
{
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, 800.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolShipLand), false, this);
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

bool ASkyburnProtocolShipPawn::CanLandNow(const FHitResult& GroundHit) const
{
	const bool bAutomaticGear = HullMesh && SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh());
	if ((!bGearDown && !bAutomaticGear) || !GroundHit.bBlockingHit)
	{
		return false;
	}

	const float HeightAboveLandedPose = bAutomaticGear
		? static_cast<float>(HullMesh->GetComponentLocation().Z - GroundHit.ImpactPoint.Z)
		: (GetActorLocation().Z - GroundHit.ImpactPoint.Z) - SkyburnProtocolShipTuning::ShipClearanceCm;
	// Retractable gear needs the ship to descend close to the ground; low hovering remains possible above this.
	const float MaxLandingAltitude = bAutomaticGear ? 175.f : SkyburnProtocolShipTuning::LandMaxAltitudeCm;
	if (HeightAboveLandedPose > MaxLandingAltitude)
	{
		return false;
	}
	if (FlightVelocity.Size() > SkyburnProtocolShipTuning::LandMaxSpeedCms)
	{
		return false;
	}

	const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(GroundHit.ImpactNormal.Z, -1.f, 1.f)));
	return Slope <= SkyburnProtocolShipTuning::LandMaxSlopeDegrees;
}

void ASkyburnProtocolShipPawn::EnterLandedState(const FHitResult& GroundHit)
{
	bLanded = true;
	bHoverEngaged = false;
	if (HullMesh && bHullBaseCaptured)
	{
		VisualPitchTilt = 0.f;
		VisualBankRoll = 0.f;
		HullMesh->SetRelativeLocation(BaseHullRelLoc);
		HullMesh->SetRelativeRotation(BaseHullRelRot);
	}
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE landed"));
	bGearDown = true;
	bManualGearExtended = false;
	if (HullMesh && SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh()))
	{
		GearAlpha = 1.f;
		SkyburnC2Gear::Apply(this, GearAlpha);
	}
	FlightVelocity = FVector::ZeroVector;
	const FVector Snap = GroundHit.ImpactPoint + FVector(0.f, 0.f, bImportedHull ? 40.f : SkyburnProtocolShipTuning::ShipClearanceCm);
	SetActorLocation(Snap, false);
	if (bImportedHull)
	{
		SkyburnProtocolSnapLoanSkiffToFloor(this);
	}
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	if (HasAuthority())
	{
		MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Land), static_cast<uint8>(ESkyburnProtocolFX::Dust), Snap);
	}
}

void ASkyburnProtocolShipPawn::BeginTakeoff()
{
	bLanded = false;
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE takeoff"));
	TakeoffGraceRemaining = SkyburnProtocolShipTuning::TakeoffGraceSeconds;
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	const FVector Lifted = GetActorLocation() + FVector(0.f, 0.f, 80.f);
	SetActorLocation(Lifted, false);
	FlightVelocity.Z = FMath::Max(FlightVelocity.Z, 900.f);
}

void ASkyburnProtocolShipPawn::UpdateLandingAndTakeoff(float DeltaSeconds)
{
	if (TakeoffGraceRemaining > 0.f)
	{
		TakeoffGraceRemaining -= DeltaSeconds;
	}

	if (bLanded || bAbandonedFalling)
	{
		if (bAbandonedFalling) return;
		FlightVelocity = FVector::ZeroVector;
		const bool bWantTakeoff = bEnginesReady && (MoveAxis.Y > 0.2f || LiftAxis > 0.2f || bBoost);
		if (bWantTakeoff && HasAuthority())
		{
			BeginTakeoff();
		}
		return;
	}

	if (!HasAuthority() || TakeoffGraceRemaining > 0.f || bHoverEngaged)
	{
		return;
	}

	FHitResult GroundHit;
	if (LiftAxis <= 0.05f && MoveAxis.Y <= 0.15f && !bBoost && TraceLandingSurface(GroundHit) && CanLandNow(GroundHit))
	{
		EnterLandedState(GroundHit);
	}
}

void ASkyburnProtocolShipPawn::UpdateEngineStartup(float DeltaSeconds)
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

	const bool bWantStart = bEngineHold;
	bEngineStarting = bWantStart;
	if (!bWantStart)
	{
		return;
	}

	EngineStartupProgress = FMath::Clamp(EngineStartupProgress + DeltaSeconds / FMath::Max(0.1f, RuntimeStats.EngineStartupSeconds), 0.f, 1.f);
	if (EngineStartupProgress >= 1.f)
	{
		bEnginesReady = true;
		UE_LOG(LogTemp, Log, TEXT("SHIPSTATE engines-ready"));
		bEngineStarting = false;
		MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::ShipEngine), static_cast<uint8>(ESkyburnProtocolFX::EngineExhaust), GetActorLocation());
	}
}

void ASkyburnProtocolShipPawn::SimulateFlight(float DeltaSeconds)
{
	if (bLanded || !bEnginesReady || bTabletOpen || (LocalStarMap && LocalStarMap->IsOpen()))
	{
		return;
	}

	FRotator ControlRot = GetControlRotation();
	ControlRot.Pitch = FRotator::NormalizeAxis(ControlRot.Pitch);
	// Small steering offsets should not leave the ship nose-down in level flight.
	// Explicit lift remains available with Space and Ctrl/C.
	if (FMath::Abs(ControlRot.Pitch) <= 12.f)
	{
		ControlRot.Pitch = 0.f;
	}
	else
	{
		ControlRot.Pitch -= FMath::Sign(ControlRot.Pitch) * 12.f;
	}
	const FRotator TargetRot(ControlRot.Pitch, ControlRot.Yaw, 0.f);
	const float TurnRate = 4.5f * RuntimeStats.Handling * (bPrecision ? 0.45f : 1.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaSeconds, TurnRate));

	if (bTestInputOverride)
	{
		MoveAxis = FVector2D(TestRight, TestForward);
		LiftAxis = TestLift;
		bBoostInput = bTestBoost;
		bBoost = bBoostInput && !bBoostLocked && BoostFraction > 0.f && ActiveSeatIndex == 0 && StoredPilot;
	}

	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	const FVector Up = FVector::UpVector;
	const float VerticalCmd = FMath::Clamp(LiftAxis + DiveAxis, -1.f, 1.f);
	FVector Wish = Forward * MoveAxis.Y + Right * MoveAxis.X + Up * VerticalCmd;
	if (!Wish.IsNearlyZero())
	{
		Wish.Normalize();
	}

	const float Accel = (bBoost ? RuntimeStats.BoostAcceleration : RuntimeStats.Acceleration);
	const float MaxSpeed = (bBoost ? RuntimeStats.BoostSpeed : RuntimeStats.MaxSpeed) * (bGearDown ? 0.85f : 1.f);
	const FVector TargetVel = Wish * MaxSpeed;
	// Smooth hover-to-forward blend: responsive acceleration when thrusting, gentle floaty damping in hover
	const float BlendRate = Wish.IsNearlyZero() ? 2.1f : (Accel / FMath::Max(1.f, MaxSpeed) * 3.2f);
	FlightVelocity = FMath::VInterpTo(FlightVelocity, TargetVel, DeltaSeconds, BlendRate);
	FlightVelocity = FlightVelocity.GetClampedToMaxSize(MaxSpeed);

	// Hover bob, auto-level, and gentle banking on HullMesh visual
	if (HullMesh)
	{
		if (!bHullBaseCaptured)
		{
			BaseHullRelLoc = HullMesh->GetRelativeLocation();
			BaseHullRelRot = HullMesh->GetRelativeRotation();
			PrevActorYaw = GetActorRotation().Yaw;
			bHullBaseCaptured = true;
		}
		HoverBobTime += DeltaSeconds;
		const float Speed2D = FlightVelocity.Size2D();
		const float HoverFactor = FMath::Clamp(1.f - Speed2D / 900.f, 0.f, 1.f);
		const float BobZ = FMath::Sin(HoverBobTime * 2.5f) * 14.f * HoverFactor;
		HullMesh->SetRelativeLocation(BaseHullRelLoc + FVector(0.f, 0.f, BobZ));

		const float CurYaw = GetActorRotation().Yaw;
		const float YawRate = (DeltaSeconds > KINDA_SMALL_NUMBER) ? FMath::FindDeltaAngleDegrees(PrevActorYaw, CurYaw) / DeltaSeconds : 0.f;
		PrevActorYaw = CurYaw;
		const float TargetBank = FMath::Clamp(MoveAxis.X * 15.f + YawRate * 0.28f, -22.f, 22.f);
		const float TargetTilt = 0.f; // Level flight: forward thrust does not dip the nose.
		VisualBankRoll = FMath::FInterpTo(VisualBankRoll, TargetBank, DeltaSeconds, 5.f);
		VisualPitchTilt = FMath::FInterpTo(VisualPitchTilt, TargetTilt, DeltaSeconds, 5.f);
		// Bank around the flight axis, independent of the imported mesh's own yaw.
		const FQuat BankQuat(FVector::ForwardVector, FMath::DegreesToRadians(VisualBankRoll));
		HullMesh->SetRelativeRotation((BankQuat * BaseHullRelRot.Quaternion()).Rotator());
	}

	if (bHoverEngaged)
	{
		FlightVelocity = FVector::ZeroVector;
		SetActorLocation(HoverHoldLocation, false);
		SetActorRotation(FRotator(0.f, HoverHoldYaw, 0.f));
		return;
	}

	const FVector Delta = FlightVelocity * DeltaSeconds;
	FHitResult Hit;
	// Attached cargo-access meshes use BlockAll. After takeoff grace the sweep hits them and cancels thrust.
	TArray<AActor*> AttachedActors;
	GetAttachedActors(AttachedActors);
	if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(GetRootComponent()))
	{
		for (AActor* Attached : AttachedActors)
		{
			if (Attached)
			{
				RootPrim->IgnoreActorWhenMoving(Attached, true);
			}
		}
	}
	// Keep the sweep during takeoff grace when moving downward so the hull cannot drop through the pad.
	const bool bSweepMove = TakeoffGraceRemaining <= 0.f || Delta.Z < -1.f;
	AddActorWorldOffset(Delta, bSweepMove, &Hit);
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

FVector ASkyburnProtocolShipPawn::GetAtmosphereOrigin() const
{
	return FVector::ZeroVector;
}

bool ASkyburnProtocolShipPawn::IsOutsideAtmosphere() const
{
	if (const AAtmosphereBoundaryVolume* Volume = AAtmosphereBoundaryVolume::FindInWorld(this))
	{
		return Volume->IsPastLeaveMargin(GetActorLocation());
	}

	const FVector Loc = GetActorLocation();
	const FVector Origin = GetAtmosphereOrigin();
	const float Horizontal = FVector::Dist2D(Loc, Origin);
	const float Ceiling = SkyburnProtocolShipTuning::AtmosphereCeilingCm + SkyburnProtocolShipTuning::LeaveMarginCm;
	const float Radius = SkyburnProtocolShipTuning::ZoneRadiusCm + SkyburnProtocolShipTuning::LeaveMarginCm;
	return Loc.Z >= Ceiling || Horizontal >= Radius;
}

bool ASkyburnProtocolShipPawn::IsBeingChased() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	TArray<AActor*> Ships;
	UGameplayStatics::GetAllActorsOfClass(World, ASkyburnProtocolShipPawn::StaticClass(), Ships);
	for (AActor* Actor : Ships)
	{
		if (Actor && Actor != this && FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= SkyburnProtocolShipTuning::ChaseRadiusCm)
		{
			if (const ASkyburnProtocolShipPawn* Other = Cast<ASkyburnProtocolShipPawn>(Actor))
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
		if (Actor && FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= SkyburnProtocolShipTuning::ChaseRadiusCm * 0.6f)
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

void ASkyburnProtocolShipPawn::UpdateAtmosphereExit(float DeltaSeconds)
{
	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetController());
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
		PC->SetAtmosphereHoldProgress(FMath::Clamp(AtmosphereHoldTime / SkyburnProtocolConstants::AtmosphereExitHoldSeconds, 0.f, 1.f), true);
		return;
	}

	AtmosphereHoldTime += DeltaSeconds;
	const float Progress = FMath::Clamp(AtmosphereHoldTime / SkyburnProtocolConstants::AtmosphereExitHoldSeconds, 0.f, 1.f);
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

void ASkyburnProtocolShipPawn::ServerCompleteAtmosphereExit_Implementation()
{
	CompleteAtmosphereExit();
}

void ASkyburnProtocolShipPawn::CompleteAtmosphereExit()
{
	if (!HasAuthority() || bExtractNotified)
	{
		return;
	}

	bExtractNotified = true;
	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake)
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

void ASkyburnProtocolShipPawn::OpenStarMapTransition()
{
	if (!IsLocallyControlled() || !GetWorld())
	{
		return;
	}

	if (!LocalStarMap)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LocalStarMap = GetWorld()->SpawnActor<ASkyburnProtocolStarMapActor>(ASkyburnProtocolStarMapActor::StaticClass(), FVector(0.f, 0.f, 80000.f), FRotator::ZeroRotator, Params);
	}
	if (LocalStarMap)
	{
		LocalStarMap->OpenFor(Cast<APlayerController>(GetController()));
	}
}

bool ASkyburnProtocolShipPawn::IsCombatAllowed() const
{
	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (!GS)
	{
		return true;
	}
	if (GS->bSafeZone || !GS->bCombatEnabled || GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Haven)
	{
		return false;
	}
	return true;
}

void ASkyburnProtocolShipPawn::ApplyShipDamage(float Damage, AActor* InstigatorActor)
{
	if (ShipId == ESkyburnProtocolShipId::LoanSkiff)
	{
		// LoanSkiff is indestructible
		return;
	}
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

	MulticastPlayShipFeel(static_cast<uint8>(ESkyburnProtocolAudioEvent::Hit), static_cast<uint8>(ESkyburnProtocolFX::Sparks), GetActorLocation());

	if (Hull <= 0.f && StoredPilot)
	{
		RequestExit(true);
	}
}

float ASkyburnProtocolShipPawn::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	(void)DamageEvent;
	(void)EventInstigator;
	ApplyShipDamage(DamageAmount, DamageCauser);
	return DamageAmount;
}

void ASkyburnProtocolShipPawn::UpdateCombatRegen(float DeltaSeconds)
{
	TimeSinceCombat += DeltaSeconds;
	if (!HasAuthority())
	{
		return;
	}
	if (TimeSinceCombat >= SkyburnProtocolShipTuning::ShieldRegenDelaySeconds && Shield < MaxShield)
	{
		Shield = FMath::Min(MaxShield, Shield + RuntimeStats.ShieldRegenPerSecond * DeltaSeconds);
	}
}

void ASkyburnProtocolShipPawn::UpdateGearAnimation(float DeltaSeconds)
{
	if (HullMesh && SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh()))
	{
		float Height = BIG_NUMBER;
		FHitResult Ground;
		if (!bLanded && SkyburnC2Gear::TraceGround(this, HullMesh, 2200.f, Ground))
		{
			Height = static_cast<float>(HullMesh->GetComponentLocation().Z - Ground.ImpactPoint.Z);
		}
		if (HasAuthority())
		{
			const bool bLowHover = bHoverEngaged && Height <= GearHoverDeployHeight;
			// Extend during a descent so the feet are down before touchdown.
			const bool bDescendingToLand = !bHoverEngaged && !bBoost && TakeoffGraceRemaining <= 0.f
				&& LiftAxis <= 0.05f && Height <= 1800.f
				&& (LiftAxis < -0.05f || DiveAxis < -0.05f || FlightVelocity.Z < -30.f);
			const bool bLowFall = bAbandonedFalling && Height <= 1400.f;
			bGearDown = bLanded || bLowHover || bDescendingToLand || bLowFall || bManualGearExtended;
		}
		const float Target = bGearDown ? 1.f : 0.f;
		if (bLanded || !HasActorBegunPlay())
		{
			GearAlpha = 1.f;
		}
		else
		{
			// Authored animation: frames 1-60 at 30 frames per second.
			GearAlpha = FMath::FInterpConstantTo(GearAlpha, Target, DeltaSeconds, 30.f / 59.f);
		}
		SkyburnC2Gear::Apply(this, GearAlpha);
		return;
	}
	const float Target = bGearDown ? 1.f : 0.f;
	GearAlpha = FMath::FInterpTo(GearAlpha, Target, DeltaSeconds, 6.f);
	const float Z = FMath::Lerp(-20.f, -70.f, GearAlpha);
	const float ScaleZ = FMath::Lerp(0.12f, 0.55f, GearAlpha);
	if (bImportedHull)
	{
		return;
	}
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

void ASkyburnProtocolShipPawn::SpawnManeuverFX()
{
	if (FMath::Abs(MoveAxis.X) > 0.2f)
	{
		const FVector Side = GetActorLocation() + GetActorRightVector() * (MoveAxis.X > 0.f ? -90.f : 90.f);
		USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::EngineExhaust, Side, GetActorRotation());
	}
	if (FMath::Abs(LiftAxis) > 0.2f)
	{
		const FVector Vent = GetActorLocation() + FVector(0.f, 0.f, LiftAxis > 0.f ? -60.f : 60.f);
		USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::Smoke, Vent, GetActorRotation());
	}
}

void ASkyburnProtocolShipPawn::UpdatePresentation(float DeltaSeconds)
{
	ExhaustTimer -= DeltaSeconds;
	ManeuverTimer -= DeltaSeconds;
	EngineAudioTimer -= DeltaSeconds;

	if (bEnginesReady && ExhaustTimer <= 0.f)
	{
		ExhaustTimer = 0.18f;
		const FVector ExhaustLoc = GetActorLocation() - GetActorForwardVector() * 200.f;
		USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::EngineExhaust, ExhaustLoc, GetActorRotation());
	}

	if (bEnginesReady && ManeuverTimer <= 0.f && !bLanded)
	{
		ManeuverTimer = 0.12f;
		SpawnManeuverFX();
	}

	if (IsLocallyControlled() && (bEnginesReady || bEngineStarting) && EngineAudioTimer <= 0.f)
	{
		EngineAudioTimer = bEngineStarting ? 0.35f : 0.55f;
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::ShipEngine, GetActorLocation(), RuntimeStats.Tier);
	}

	if (FollowCamera && CockpitCamera)
	{
		// Ground-wash dust ring when hovering low over terrain/pad
	DustRingTimer -= DeltaSeconds;
	if (bEnginesReady && !bLanded && DustRingTimer <= 0.f)
	{
		FHitResult GroundHit;
		if (TraceLandingSurface(GroundHit) && GroundHit.Distance < 850.f)
		{
			DustRingTimer = 0.22f;
			USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::Dust, GroundHit.ImpactPoint + FVector(0.f, 0.f, 18.f), FRotator(90.f, 0.f, 0.f));
		}
	}

	const float TargetFOV = bBoost ? (ShipCameraBaseFOV + ChaseBoostFOVPush) : ShipCameraBaseFOV;
		FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, 8.f));
		CockpitCamera->SetFieldOfView(FollowCamera->FieldOfView);
	}
}

void ASkyburnProtocolShipPawn::EnsureLocalWidgets()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (!ShipHud)
	{
		ShipHud = CreateWidget<USkyburnProtocolShipHUDWidget>(PC, USkyburnProtocolShipHUDWidget::StaticClass());
		if (ShipHud)
		{
			ShipHud->AddToViewport(5);
		}
	}
	if (!TabletWidget)
	{
		TabletWidget = CreateWidget<USkyburnProtocolShipTabletWidget>(PC, USkyburnProtocolShipTabletWidget::StaticClass());
	}
}

void ASkyburnProtocolShipPawn::DestroyLocalWidgets()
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

void ASkyburnProtocolShipPawn::UpdateLocalHud()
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

float ASkyburnProtocolShipPawn::GetExitHoldProgress() const
{
	const float Needed = bLanded ? SkyburnProtocolShipTuning::ParkedExitHoldSeconds : SkyburnProtocolShipTuning::BailExitHoldSeconds;
	return FMath::Clamp(ExitHoldTime / Needed, 0.f, 1.f);
}

float ASkyburnProtocolShipPawn::GetHullPercent() const
{
	return MaxHull > 0.f ? Hull / MaxHull : 0.f;
}

float ASkyburnProtocolShipPawn::GetShieldPercent() const
{
	return MaxShield > 0.f ? Shield / MaxShield : 0.f;
}

FText ASkyburnProtocolShipPawn::GetFlightPrompt() const
{
	if (!StoredPilot)
	{
		return FText::FromString(TEXT("Hold E Enter"));
	}
	if (!bEnginesReady)
	{
		return FText::FromString(TEXT("Hold F to start engines"));
	}
	if (bLanded)
	{
		return FText::FromString(TEXT("W takeoff   G gear   H hold   Hold E exit"));
	}
	if (bHoverEngaged)
	{
		return FText::FromString(bGearDown ? TEXT("Hover on   H release   G raise gear   Hold E bail") : TEXT("Hover on   H release   G gear   Hold E bail"));
	}
	return FText::FromString(bGearDown ? TEXT("H hover   G raise gear   Hold E bail") : TEXT("H hover   G gear   Hold E bail"));
}

void ASkyburnProtocolShipPawn::MulticastPlayShipFeel_Implementation(uint8 AudioEvent, uint8 FX, FVector_NetQuantize Location)
{
	USkyburnProtocolAudioLibrary::PlayEvent(this, static_cast<ESkyburnProtocolAudioEvent>(AudioEvent), Location, RuntimeStats.Tier);
	USkyburnProtocolFXLibrary::SpawnFX(this, static_cast<ESkyburnProtocolFX>(FX), Location, GetActorRotation());
}


namespace
{
	bool SkyburnMapUsesFallSafety(const UWorld* World)
	{
		if (!World)
		{
			return false;
		}
		const FString Map = World->GetMapName();
		return Map.Contains(TEXT("Homestead")) || Map.Contains(TEXT("Ashwake")) || Map.Contains(TEXT("Haven"));
	}

	bool SkyburnMapBlocksEdge(const UWorld* World)
	{
		if (!World)
		{
			return false;
		}
		const FString Map = World->GetMapName();
		// Ashwake extraction is leaving the boundary by design, so do not wall it in.
		return Map.Contains(TEXT("Homestead")) || Map.Contains(TEXT("Haven"));
	}

	FVector SkyburnSafeRespawnLocation(UWorld* World, const FVector& Fallback)
	{
		FVector Best = Fallback;
		bool bFoundPad = false;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!Actor)
			{
				continue;
			}
			const FString Label = Actor->GetActorNameOrLabel();
			if (Label.Contains(TEXT("LandingPad")))
			{
				Best = Actor->GetActorLocation() + FVector(0.f, 0.f, 180.f);
				bFoundPad = true;
				break;
			}
			if (!bFoundPad && Label.Contains(TEXT("PlayerStart")))
			{
				Best = Actor->GetActorLocation() + FVector(0.f, 0.f, 120.f);
			}
		}
		return Best;
	}
}

void ASkyburnProtocolShipPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Collision)
	{
		Collision->SetUseCCD(true);
		Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		if (Collision->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
	}
	if (SkyburnMapUsesFallSafety(GetWorld()))
	{
		FVector Loc = GetActorLocation();
		if (SkyburnMapBlocksEdge(GetWorld()))
		{
			const float Limit = 98000.f;
			const float CX = FMath::Clamp(Loc.X, -Limit, Limit);
			const float CY = FMath::Clamp(Loc.Y, -Limit, Limit);
			if (!FMath::IsNearlyEqual(CX, Loc.X, 1.f) || !FMath::IsNearlyEqual(CY, Loc.Y, 1.f))
			{
				Loc.X = CX;
				Loc.Y = CY;
				SetActorLocation(Loc, false);
				FlightVelocity.X = 0.f;
				FlightVelocity.Y = 0.f;
				UE_LOG(LogTemp, Warning, TEXT("SHIPSAFETY edge clamp %s"), *Loc.ToCompactString());
			}
		}

		bool bUnderTerrain = false;
		FHitResult GroundHit;
		FCollisionQueryParams SafetyParams(SCENE_QUERY_STAT(SkyburnShipFallSafety), true, this);
		if (StoredPilot)
		{
			SafetyParams.AddIgnoredActor(StoredPilot);
		}
		const FVector TraceStart(Loc.X, Loc.Y, FMath::Max(Loc.Z + 5000.f, 80000.f));
		const FVector TraceEnd(Loc.X, Loc.Y, -200000.f);
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_WorldStatic, SafetyParams) && GroundHit.GetActor())
		{
			const FString HitClass = GroundHit.GetActor()->GetClass()->GetName();
			if (HitClass.Contains(TEXT("Landscape")) && Loc.Z < GroundHit.ImpactPoint.Z - 150.f)
			{
				bUnderTerrain = true;
				const float ExtentZ = Collision ? Collision->GetScaledBoxExtent().Z : 150.f;
				FVector Fix = Loc;
				Fix.Z = GroundHit.ImpactPoint.Z + FMath::Max(ExtentZ, 80.f) + 10.f;
				SetActorLocation(Fix, false);
				FlightVelocity = FVector::ZeroVector;
				UE_LOG(LogTemp, Warning, TEXT("SHIPSAFETY under terrain %.1f ground %.1f -> %.1f"), Loc.Z, GroundHit.ImpactPoint.Z, Fix.Z);
			}
		}

		if (!bUnderTerrain && Loc.Z < -4000.f)
		{
			const FVector Dest = SkyburnSafeRespawnLocation(GetWorld(), FVector(0.f, 0.f, 400.f));
			if (bAbandonedFalling)
			{
				StopAbandonedFall(false);
			}
			SetActorLocation(Dest, false);
			FlightVelocity = FVector::ZeroVector;
			bLanded = true;
			if (Collision)
			{
				Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
			UE_LOG(LogTemp, Warning, TEXT("SHIPSAFETY respawn from %.1f to %s"), Loc.Z, *Dest.ToCompactString());
		}
	}


	PollFallbackKeys();
	UpdateFlipRecovery(DeltaSeconds);
	UpdateBoostPool(DeltaSeconds);
	if (IsLocallyControlled() && bSeatSwitchHolding)
	{
		SeatSwitchHoldTime += DeltaSeconds;
		if (SeatSwitchHoldTime >= 2.0f)
		{
			bSeatSwitchHolding = false;
			SeatSwitchHoldTime = 0.f;
			SwitchSeat();
		}
	}
	if (bAbandonedFalling && HasAuthority())
	{
		UpdateAbandonedFall(DeltaSeconds);
	}
	SendLocalInput();
	UpdateEngineStartup(DeltaSeconds);
	UpdateLandingAndTakeoff(DeltaSeconds);

	if (HasAuthority() || IsLocallyControlled())
	{
		SimulateFlight(DeltaSeconds);
	}
	UpdateChaseCamera(DeltaSeconds);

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

void ASkyburnProtocolShipPawn::TogglePerspective()
{
	bFirstPerson = !bFirstPerson;
	FollowCamera->SetActive(!bFirstPerson);
	CockpitCamera->SetActive(bFirstPerson);
}

void ASkyburnProtocolShipPawn::StartSeatSwitchHold()
{
	bSeatSwitchHolding = true;
	SeatSwitchHoldTime = 0.f;
}

void ASkyburnProtocolShipPawn::StopSeatSwitchHold()
{
	bSeatSwitchHolding = false;
	SeatSwitchHoldTime = 0.f;
}

void ASkyburnProtocolShipPawn::SwitchSeat()
{
	ActiveSeatIndex = (ActiveSeatIndex == 0) ? 1 : 0;
	if (ActiveSeatIndex != 0) { bBoost = false; }
	UE_LOG(LogTemp, Log, TEXT("SHIPSEAT switched to %s"), ActiveSeatIndex == 0 ? TEXT("Pilot (Front)") : TEXT("Passenger (Rear)"));
}


void ASkyburnProtocolShipPawn::SetFlightTestInputs(bool bEnable, float InForward, float InRight, float InLift, bool bInBoost)
{
	bTestInputOverride = bEnable;
	TestForward = InForward;
	TestRight = InRight;
	TestLift = InLift;
	bTestBoost = bInBoost;
	bBoostInput = bEnable && bInBoost;
	bBoost = bBoostInput && !bBoostLocked && BoostFraction > 0.f;
	if (!bEnable)
	{
		MoveAxis = FVector2D::ZeroVector;
		LiftAxis = 0.f;
		DiveAxis = 0.f;
		bBoost = false;
	}
}

void ASkyburnProtocolShipPawn::ForceEnginesReadyForTest()
{
	bEnginesReady = true;
	bEngineStarting = false;
	EngineStartupProgress = 1.f;
	if (bLanded)
	{
		BeginTakeoff();
	}
}

void ASkyburnProtocolShipPawn::ToggleHover()
{
	if (ActiveSeatIndex != 0 || bTabletOpen)
	{
		return;
	}
	SetHoverEnabled(!bHoverEngaged);
}

void ASkyburnProtocolShipPawn::SetHoverEnabled(bool bEnable)
{
	if (!HasAuthority())
	{
		ServerSetHoverEnabled(bEnable);
		return;
	}
	bHoverEngaged = bEnable && !bLanded && !bAbandonedFalling;
	if (bHoverEngaged)
	{
		HoverHoldLocation = GetActorLocation();
		HoverHoldYaw = GetActorRotation().Yaw;
		FlightVelocity = FVector::ZeroVector;
	}
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE hover=%d"), bHoverEngaged ? 1 : 0);
}

void ASkyburnProtocolShipPawn::ServerSetHoverEnabled_Implementation(bool bEnable)
{
	SetHoverEnabled(bEnable);
}

void ASkyburnProtocolShipPawn::StartAbandonedFall()
{
	if (!HasAuthority() || !Collision || bAbandonedFalling)
	{
		return;
	}
	bAbandonedFalling = true;
	AbandonedFallTime = 0.f;
	AbandonedSettleTime = 0.f;
	AbandonedSlowTime = 0.f;
	bHoverEngaged = false;

	SavedLinearDamping = Collision->GetLinearDamping();
	SavedAngularDamping = Collision->GetAngularDamping();
	SavedPhysicalMaterial = Collision->BodyInstance.GetPhysMaterialOverride();

	AbandonedPhysicalMaterial = NewObject<UPhysicalMaterial>(this);
	AbandonedPhysicalMaterial->Friction = 0.65f;
	AbandonedPhysicalMaterial->StaticFriction = 0.8f;
	AbandonedPhysicalMaterial->Restitution = 0.25f;
	AbandonedPhysicalMaterial->bOverrideRestitutionCombineMode = true;
	AbandonedPhysicalMaterial->RestitutionCombineMode = EFrictionCombineMode::Max;

	Collision->SetMobility(EComponentMobility::Movable);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetUseCCD(true);
	Collision->SetPhysMaterialOverride(AbandonedPhysicalMaterial);
	Collision->SetLinearDamping(0.05f);
	Collision->SetAngularDamping(1.2f);
	Collision->SetSimulatePhysics(true);
	Collision->SetEnableGravity(true);
	Collision->SetPhysicsLinearVelocity(FlightVelocity);
	Collision->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	Collision->WakeAllRigidBodies();
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE abandoned falling loc=%s physics=%d"), *GetActorLocation().ToCompactString(), Collision->IsSimulatingPhysics() ? 1 : 0);
}

void ASkyburnProtocolShipPawn::UpdateAbandonedFall(float DeltaSeconds)
{
	if (!Collision || !GetWorld())
	{
		return;
	}

	AbandonedFallTime += DeltaSeconds;
	const FVector Loc = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnAbandonedShip), false, this);
	const FVector Extent = Collision->GetScaledBoxExtent();
	FHitResult Ground;
	const float Down = FMath::Max(static_cast<float>(Extent.Size()), 300.f) + 100.f;
	bool bNearGround = GetWorld()->LineTraceSingleByChannel(Ground, Loc + FVector(0.f, 0.f, 50.f), Loc - FVector(0.f, 0.f, Down), ECC_WorldStatic, Params);
	if (!bNearGround)
	{
		bNearGround = GetWorld()->LineTraceSingleByChannel(Ground, Loc + FVector(0.f, 0.f, 50.f), Loc - FVector(0.f, 0.f, Down), ECC_WorldDynamic, Params);
	}

	const float CollisionBottom = Loc.Z - static_cast<float>(Extent.Z);
	bool bContact = bNearGround && (CollisionBottom - Ground.ImpactPoint.Z < 120.f || Loc.Z - Ground.ImpactPoint.Z < Extent.X * 0.65f && GetActorUpVector().Z < 0.7f);
	// The ship may come to rest on a rock or ledge under one edge.
	const FBox CurrentBounds = SkyburnProtocolMeshBounds(this);
	if (!bContact && CurrentBounds.IsValid)
	{
		const FVector Center = CurrentBounds.GetCenter();
		const FVector Half = CurrentBounds.GetExtent();
		for (int32 X = -1; X <= 1 && !bContact; ++X)
		{
			for (int32 Y = -1; Y <= 1 && !bContact; ++Y)
			{
				const FVector Start(Center.X + X * Half.X * 0.75f, Center.Y + Y * Half.Y * 0.75f, CurrentBounds.Max.Z);
				const FVector End(Start.X, Start.Y, CurrentBounds.Min.Z - 80.f);
				FHitResult EdgeHit;
				if (GetWorld()->LineTraceSingleByChannel(EdgeHit, Start, End, ECC_WorldStatic, Params) && EdgeHit.bBlockingHit)
				{
					bContact = FlightVelocity.Z > -350.f || Collision->GetPhysicsLinearVelocity().Z > -350.f;
				}
			}
		}
		if (!bContact && AbandonedFallTime > 1.f && Collision->IsSimulatingPhysics()
			&& Collision->GetPhysicsLinearVelocity().Size() < 30.f)
		{
			bContact = true;
		}
	}

	if (!Collision->IsSimulatingPhysics())
	{
		// Fallback if a platform cannot create a rigid body: integrate gravity with a sweep.
		FlightVelocity.Z += GetWorld()->GetGravityZ() * DeltaSeconds;
		FHitResult Hit;
		AddActorWorldOffset(FlightVelocity * DeltaSeconds, true, &Hit);
		if (Hit.bBlockingHit)
		{
			if (Hit.ImpactNormal.Z > 0.4f && FlightVelocity.Z < -250.f)
			{
				FlightVelocity.Z = -FlightVelocity.Z * 0.25f;
				FlightVelocity.X *= 0.6f;
				FlightVelocity.Y *= 0.6f;
				AddActorWorldOffset(Hit.ImpactNormal * 2.f, false);
			}
			else
			{
				FlightVelocity = FVector::VectorPlaneProject(FlightVelocity, Hit.ImpactNormal) * 0.8f;
				if (Hit.ImpactNormal.Z > 0.4f)
				{
					StopAbandonedFall(true);
				}
			}
		}
		return;
	}

	FlightVelocity = Collision->GetPhysicsLinearVelocity();
	if (bContact && AbandonedFallTime > 0.8f && FlightVelocity.Size() < 100.f)
	{
		AbandonedSlowTime += DeltaSeconds;
		if (AbandonedSlowTime >= 2.0f)
		{
			// Obstacles can prevent the physics body from righting itself.
			StopAbandonedFall(true);
			return;
		}
	}
	else
	{
		AbandonedSlowTime = 0.f;
	}
	if (bContact)
	{
		// Let the first impact bounce; then gently right the ship.
		if (AbandonedFallTime > 0.15f)
		{
			const FVector Up = GetActorUpVector();
			FVector Axis = FVector::CrossProduct(Up, FVector::UpVector);
			if (Up.Z < -0.95f)
			{
				Axis = GetActorRightVector();
			}
			const FVector Angular = Collision->GetPhysicsAngularVelocityInRadians();
			const FVector DesiredAngular(Axis.X * 2.2f, Axis.Y * 2.2f, Angular.Z * 0.8f);
			Collision->SetPhysicsAngularVelocityInRadians(FMath::Lerp(Angular, DesiredAngular, 1.f - FMath::Exp(-3.f * DeltaSeconds)));
		}

		const bool bSlow = FlightVelocity.Size() < 140.f;
		if (bSlow && GetActorUpVector().Z > 0.9f)
		{
			AbandonedSettleTime += DeltaSeconds;
		}
		else
		{
			AbandonedSettleTime = FMath::Max(0.f, AbandonedSettleTime - DeltaSeconds * 0.5f);
		}
		if (AbandonedSettleTime >= 0.45f || (AbandonedFallTime > 12.f && FlightVelocity.Size() < 400.f))
		{
			StopAbandonedFall(true);
		}
	}
	else
	{
		AbandonedSettleTime = 0.f;
	}
}

void ASkyburnProtocolShipPawn::StopAbandonedFall(bool bSettle)
{
	if (!bAbandonedFalling)
	{
		return;
	}
	bAbandonedFalling = false;
	if (Collision)
	{
		Collision->SetSimulatePhysics(false);
		Collision->SetEnableGravity(false);
		Collision->SetLinearDamping(SavedLinearDamping);
		Collision->SetAngularDamping(SavedAngularDamping);
		Collision->SetPhysMaterialOverride(SavedPhysicalMaterial);
	}
	AbandonedPhysicalMaterial = nullptr;
	FlightVelocity = FVector::ZeroVector;

	if (!bSettle)
	{
		return;
	}

	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	if (HullMesh && SkyburnC2Gear::IsGearMesh(HullMesh->GetStaticMesh()))
	{
		bGearDown = true;
		bManualGearExtended = false;
		GearAlpha = 1.f;
		SkyburnC2Gear::Apply(this, GearAlpha);
	}
	if (HullMesh && bHullBaseCaptured)
	{
		HullMesh->SetRelativeLocation(BaseHullRelLoc);
		HullMesh->SetRelativeRotation(BaseHullRelRot);
		VisualBankRoll = 0.f;
		VisualPitchTilt = 0.f;
	}
	UpdateComponentTransforms();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnAbandonedSettle), false, this);
	const FVector Loc = GetActorLocation();
	FHitResult Ground;
	bool bHit = GetWorld()->LineTraceSingleByChannel(Ground, Loc + FVector(0.f, 0.f, 300.f), Loc - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Params);
	if (!bHit)
	{
		bHit = GetWorld()->LineTraceSingleByChannel(Ground, Loc + FVector(0.f, 0.f, 300.f), Loc - FVector(0.f, 0.f, 3000.f), ECC_WorldDynamic, Params);
	}
	if (bHit)
	{
		const FBox Bounds = SkyburnProtocolMeshBounds(this);
		const float Bottom = Bounds.IsValid ? static_cast<float>(Bounds.Min.Z) : static_cast<float>(Loc.Z - (Collision ? Collision->GetScaledBoxExtent().Z : 50.f));
		const FVector Initial = Loc + FVector(0.f, 0.f, Ground.ImpactPoint.Z + 2.f - Bottom);
		SetActorLocation(Initial, false);

		if (Bounds.IsValid)
		{
			const FVector Half = Bounds.GetExtent();
			const FQuat YawQuat = GetActorRotation().Quaternion();
			auto FindFloor = [&](const FVector& Offset, FVector& OutLocation) -> bool
			{
				FHitResult Floor;
				const FVector Base = Loc + Offset;
				if (!GetWorld()->LineTraceSingleByChannel(Floor, Base + FVector(0.f, 0.f, 600.f), Base - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Params))
				{
					return false;
				}
				OutLocation = Base + FVector(0.f, 0.f, Floor.ImpactPoint.Z + 2.f - Bottom);
				const FVector BoxExtent(
					Collision ? FMath::Max(20.f, static_cast<float>(Collision->GetScaledBoxExtent().X) - 20.f) : Half.X,
					Collision ? FMath::Max(20.f, static_cast<float>(Collision->GetScaledBoxExtent().Y) - 20.f) : Half.Y,
					FMath::Max(20.f, static_cast<float>(Half.Z) - 20.f));
				const FVector BoxCenter(OutLocation.X + Bounds.GetCenter().X - Loc.X,
					OutLocation.Y + Bounds.GetCenter().Y - Loc.Y,
					Floor.ImpactPoint.Z + 2.f + 20.f + BoxExtent.Z - 10.f);
				return !GetWorld()->OverlapBlockingTestByChannel(BoxCenter, YawQuat, ECC_WorldStatic, FCollisionShape::MakeBox(BoxExtent), Params);
			};

			FVector Candidate;
			if (!FindFloor(FVector::ZeroVector, Candidate))
			{
				bool bFound = false;
				for (int32 Ring = 1; Ring <= 4 && !bFound; ++Ring)
				{
					for (int32 Direction = 0; Direction < 8 && !bFound; ++Direction)
					{
						const float Angle = Direction * PI / 4.f;
						const FVector Offset(FMath::Cos(Angle) * 300.f * Ring, FMath::Sin(Angle) * 300.f * Ring, 0.f);
						if (FindFloor(Offset, Candidate))
						{
							SetActorLocation(Candidate, false);
							bFound = true;
						}
					}
				}
			}
		}
	}
	bLanded = true;
	bGearDown = true;
	if (Collision)
	{
		Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	UE_LOG(LogTemp, Log, TEXT("SHIPSTATE abandoned settled loc=%s up=%.2f"), *GetActorLocation().ToCompactString(), GetActorUpVector().Z);
}
