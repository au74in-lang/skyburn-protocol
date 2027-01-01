// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolGameMode.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolHUD.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "World/GreyboxBootstrap.h"
#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/WorldSiteMarker.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "SkyburnProtocol.h"
#include "EngineUtils.h"
#include "World/PlanetSkyRig.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/StaticMeshActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"

static FAutoConsoleCommandWithWorld GListHavenActorsCommand(
	TEXT("ListHavenActors"),
	TEXT("Log every actor class, name, and location with the HAVENACTORS prefix."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (!World)
		{
			return;
		}
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS begin map=%s"), *World->GetMapName());
		int32 Count = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (AActor* Actor = *It)
			{
				const FVector Loc = Actor->GetActorLocation();
				UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS %s %s (%.0f, %.0f, %.0f)"),
					*Actor->GetClass()->GetName(), *Actor->GetName(), Loc.X, Loc.Y, Loc.Z);
				++Count;
			}
		}
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS end count=%d"), Count);
	}));

ASkyburnProtocolGameMode::ASkyburnProtocolGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	GameStateClass = ASkyburnProtocolGameState::StaticClass();
	PlayerStateClass = ASkyburnProtocolPlayerState::StaticClass();
	PlayerControllerClass = ASkyburnProtocolPlayerController::StaticClass();
	DefaultPawnClass = ASkyburnProtocolCharacter::StaticClass();
	HUDClass = ASkyburnProtocolHUD::StaticClass();
}

void ASkyburnProtocolGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ConfigurePlanetRules();
}

void ASkyburnProtocolGameMode::ConfigurePlanetRules()
{
}

void ASkyburnProtocolGameMode::StartPlay()
{
	// PlayerStart must exist before GameMode restarts players.
	EnsureGreybox();
	APlanetSkyRig::EnsureInWorld(GetWorld(), Planet);
	KeepSingleEnvironmentActors();
	PrepareHavenView();
	LogHavenActors();
	Super::StartPlay();
	SpawnHavenServices();
	RunSpawnCheck();

	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->SetCurrentPlanet(Planet);
		GS->bCombatEnabled = bCombatEnabled;
		GS->bSafeZone = bSafeZone;
		if (Planet == ESkyburnProtocolPlanet::Ashwake)
		{
			GS->StartRaidClock();
		}
	}
}

void ASkyburnProtocolGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AttachRaiderBrains();
	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->TickRaidClock(DeltaSeconds);
	}
}

void ASkyburnProtocolGameMode::SpawnHavenServices()
{
	if (Planet != ESkyburnProtocolPlanet::Haven || !HasAuthority() || !GetWorld())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FVector MiraLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_MiraQuill"), FVector(1600.f, -1400.f, 90.f), 6.f);
	const FVector OrrinLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_OrrinBell"), FVector(1600.f, -3000.f, 90.f), 6.f);
	const FVector ShopLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_CosmeticsShop"), FVector(2200.f, -3600.f, 90.f), -84.f);

	if (ASkyburnProtocolQuestNPC* Mira = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), MiraLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Mira->NPCId = TEXT("mira");
		Mira->DisplayName = FText::FromString(TEXT("Mira Quill"));
		Mira->ApplyAppearance();
	}
	if (ASkyburnProtocolQuestNPC* Orrin = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), OrrinLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Orrin->NPCId = TEXT("orrin");
		Orrin->DisplayName = FText::FromString(TEXT("Orrin Bell"));
		Orrin->ApplyAppearance();
	}
	GetWorld()->SpawnActor<ASkyburnProtocolCosmeticsVendor>(ASkyburnProtocolCosmeticsVendor::StaticClass(), ShopLoc, FRotator(0.f, 180.f, 0.f), Params);
}

void ASkyburnProtocolGameMode::AttachRaiderBrains()
{
	if ((Planet != ESkyburnProtocolPlanet::Ashwake && Planet != ESkyburnProtocolPlanet::Homestead) || !HasAuthority() || !GetWorld())
	{
		return;
	}

	TArray<AActor*> Raiders;
	UGameplayStatics::GetAllActorsOfClass(this, ARaiderCharacter::StaticClass(), Raiders);
	for (AActor* Actor : Raiders)
	{
		if (Actor && !Actor->FindComponentByClass<USkyburnProtocolRaiderBrainComponent>())
		{
			USkyburnProtocolRaiderBrainComponent* Brain = NewObject<USkyburnProtocolRaiderBrainComponent>(Actor, TEXT("RaiderBrain"));
			Actor->AddInstanceComponent(Brain);
			Brain->RegisterComponent();
		}
	}
}

void ASkyburnProtocolGameMode::EnsureGreybox()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(World, AGreyboxBootstrap::StaticClass(), Existing);
	if (Existing.Num() > 0)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGreyboxBootstrap* Boot = World->SpawnActor<AGreyboxBootstrap>(AGreyboxBootstrap::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Boot->BuildForPlanet(Planet);
	}
}

void ASkyburnProtocolGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	SpawnStarterShipFor(NewPlayer);
}

AActor* ASkyburnProtocolGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	EnsureGreybox();
	if (AActor* Start = Super::ChoosePlayerStart_Implementation(Player))
	{
		return Start;
	}

	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), Starts);
	return Starts.Num() > 0 ? Starts[0] : nullptr;
}

APawn* ASkyburnProtocolGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	UWorld* World = GetWorld();
	UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	if (!World || !PawnClass)
	{
		return nullptr;
	}

	FTransform ClearTransform = SpawnTransform;
	{
		const FVector Probe = ClearTransform.GetLocation();
		FHitResult FloorHit;
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(SkyburnProtocolSpawnFloor), false);
		if (TraceWalkableFloor(Probe + FVector(0.f, 0.f, 400.f), Probe.Z + 400.f, FloorHit))
		{
			ClearTransform.SetLocation(FVector(Probe.X, Probe.Y, FloorHit.ImpactPoint.Z + 89.f + 5.f));
		}
	}
	const float Radius = 42.f;
	const float HalfHeight = 92.f;
	auto Blocked = [&](const FVector& Location) -> bool
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolSpawnSweep), false);
		return World->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight), Params);
	};

	if (Blocked(ClearTransform.GetLocation()))
	{
		const FVector Origin = ClearTransform.GetLocation();
		bool bFound = false;
		for (int32 Ring = 1; Ring <= 8 && !bFound; ++Ring)
		{
			const float Dist = 150.f * Ring;
			for (int32 Step = 0; Step < 8; ++Step)
			{
				const float Angle = Step * 45.f;
				FVector Candidate = Origin + FVector(FMath::Cos(FMath::DegreesToRadians(Angle)) * Dist, FMath::Sin(FMath::DegreesToRadians(Angle)) * Dist, 20.f);
				if (!Blocked(Candidate))
				{
					ClearTransform.SetLocation(Candidate);
					bFound = true;
					UE_LOG(LogSkyburnProtocol, Warning, TEXT("Spawn sweep moved pawn clear of collision to %s"), *Candidate.ToCompactString());
					break;
				}
			}
		}
	}

	FActorSpawnParameters Params;
	Params.Instigator = GetInstigator();
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APawn* Spawned = World->SpawnActor<APawn>(PawnClass, ClearTransform, Params);
	if (!Spawned)
	{
		UE_LOG(LogSkyburnProtocol, Error, TEXT("SpawnDefaultPawnAtTransform still failed at %s"), *ClearTransform.GetLocation().ToCompactString());
	}
	return Spawned;
}

void ASkyburnProtocolGameMode::KeepSingleEnvironmentActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	auto KeepOne = [World](UClass* Class)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(World, Class, Found);
		for (int32 Index = 1; Index < Found.Num(); ++Index)
		{
			if (Found[Index])
			{
				Found[Index]->Destroy();
			}
		}
	};

	KeepOne(ASkyAtmosphere::StaticClass());
	KeepOne(AExponentialHeightFog::StaticClass());
	KeepOne(ASkyLight::StaticClass());
	KeepOne(APostProcessVolume::StaticClass());
}

void ASkyburnProtocolGameMode::RunSpawnCheck()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		UE_LOG(LogSkyburnProtocol, Error, TEXT("SPAWNCHECK fail no pawn"));
		return;
	}

	const float HalfHeight = 89.f;
	const FVector Loc = Pawn->GetActorLocation();
	const float CapsuleBottom = Loc.Z - HalfHeight;
	FHitResult FloorHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolSpawnCheck), false, Pawn);
	const bool bHit = TraceWalkableFloor(FVector(Loc.X, Loc.Y, CapsuleBottom + 5.f), CapsuleBottom + 1.f, FloorHit);
	const FString HitActor = (bHit && FloorHit.GetActor()) ? FloorHit.GetActor()->GetName() : TEXT("none");
	const float Gap = bHit ? (CapsuleBottom - FloorHit.ImpactPoint.Z) : -1.f;

	bool bCameraBlocked = false;
	FString CameraDetail = TEXT("no boom");
	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Pawn))
	{
		if (USpringArmComponent* Boom = Character->FindComponentByClass<USpringArmComponent>())
		{
			const FVector Start = Boom->GetComponentLocation();
			const FVector End = Boom->GetSocketLocation(USpringArmComponent::SocketName);
			FHitResult CamHit;
			bCameraBlocked = World->LineTraceSingleByChannel(CamHit, Start, End, ECC_Camera, Params) && CamHit.bBlockingHit;
			CameraDetail = bCameraBlocked ? CamHit.GetActor()->GetName() : TEXT("clear");
		}
	}

	if (bHit && Gap >= -2.f && Gap <= 10.f && !bCameraBlocked)
	{
		UE_LOG(LogSkyburnProtocol, Log, TEXT("SPAWNCHECK ok gap=%.1f camera=%s hitActor=%s"), Gap, *CameraDetail, *HitActor);
	}
	else
	{
		UE_LOG(LogSkyburnProtocol, Error, TEXT("SPAWNCHECK fail hit=%d gap=%.1f bottom=%.1f floor=%.1f camera=%s pawn=%s hitActor=%s"),
			bHit ? 1 : 0, Gap, CapsuleBottom, bHit ? FloorHit.ImpactPoint.Z : 0.f, *CameraDetail, *Loc.ToCompactString(), *HitActor);
	}
}

bool ASkyburnProtocolGameMode::TraceWalkableFloor(const FVector& From, float MaxZ, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolWalkableFloor), false);
	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		if (*It)
		{
			Params.AddIgnoredActor(*It);
		}
	}
	const FVector End = From - FVector(0.f, 0.f, 5000.f);
	TArray<FHitResult> Hits;
	World->LineTraceMultiByChannel(Hits, From, End, ECC_Visibility, Params);
	TArray<FHitResult> StaticHits;
	World->LineTraceMultiByChannel(StaticHits, From, End, ECC_WorldStatic, Params);
	Hits.Append(StaticHits);

	bool bFound = false;
	float BestZ = -TNumericLimits<float>::Max();
	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit)
		{
			continue;
		}
		if (Hit.ImpactNormal.Z < 0.45f)
		{
			continue;
		}
		if (Hit.ImpactPoint.Z > MaxZ)
		{
			continue;
		}
		if (Hit.ImpactPoint.Z > BestZ)
		{
			BestZ = Hit.ImpactPoint.Z;
			OutHit = Hit;
			bFound = true;
		}
	}
	return bFound;
}

void ASkyburnProtocolGameMode::PrepareHavenView()
{
	UWorld* World = GetWorld();
	if (!World || Planet != ESkyburnProtocolPlanet::Haven)
	{
		return;
	}

	const FVector Spawn(0.f, -2200.f, 120.f);
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		if (!Actor || !Actor->GetStaticMeshComponent())
		{
			continue;
		}
		UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));

		const FBox Bounds = Actor->GetComponentsBoundingBox(true);
		const FVector Center = Bounds.GetCenter();
		const FVector Extent = Bounds.GetExtent();
		const bool bAhead = Center.X > Spawn.X - 200.f && Center.X < Spawn.X + 6000.f && FMath::Abs(Center.Y - Spawn.Y) < 2500.f;
		if (bAhead)
		{
			UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENVIEW %s bounds center=(%.0f,%.0f,%.0f) extent=(%.0f,%.0f,%.0f)"),
				*Actor->GetName(), Center.X, Center.Y, Center.Z, Extent.X, Extent.Y, Extent.Z);
		}

		const bool bOnViewAxis = FMath::Abs(Center.Y - Spawn.Y) < 700.f && Center.X > Spawn.X + 400.f && Center.X < Spawn.X + 4000.f;
		const bool bWide = Extent.Y > 300.f && Extent.Z > 150.f;
		const bool bPlaza = Actor->GetActorNameOrLabel().Contains(TEXT("PlayGround")) || Actor->GetActorNameOrLabel().Contains(TEXT("TerrainOuter")) || Actor->GetActorNameOrLabel().Contains(TEXT("HangarFloor"));
		if (bOnViewAxis && bWide && !bPlaza)
		{
			UE_LOG(LogSkyburnProtocol, Warning, TEXT("HAVENVIEW hiding view blocker %s width=%.0f"), *Actor->GetName(), Extent.Y * 2.f);
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
		}

		if (Actor->GetActorNameOrLabel().Contains(TEXT("PlayGround")))
		{
			if (UMaterialInterface* Deck = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Game/Materials/MI_StationDeck.MI_StationDeck"), nullptr, LOAD_NoWarn | LOAD_Quiet)))
			{
				Mesh->SetMaterial(0, Deck);
				UE_LOG(LogSkyburnProtocol, Log, TEXT("MAT plaza=%s"), *Deck->GetName());
			}
			else
			{
				UE_LOG(LogSkyburnProtocol, Warning, TEXT("MAT plaza=missing MI_StationDeck"));
			}
		}
	}
}

void ASkyburnProtocolGameMode::LogHavenActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("ListHavenActors"));
	UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS begin map=%s requested=%d"), *World->GetMapName(), bRequested ? 1 : 0);
	int32 Count = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}
		const FVector Loc = Actor->GetActorLocation();
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS %s %s (%.0f, %.0f, %.0f)"),
			*Actor->GetClass()->GetName(),
			*Actor->GetName(),
			Loc.X, Loc.Y, Loc.Z);
		++Count;
	}
	UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENACTORS end count=%d"), Count);
}

void ASkyburnProtocolGameMode::SpawnStarterShipFor(APlayerController* Player)
{
	if (!Player || !HasAuthority())
	{
		return;
	}

	APawn* Pawn = Player->GetPawn();
	const FVector Base = Pawn ? Pawn->GetActorLocation() : FVector(0.f, 0.f, 120.f);
	const FVector ShipLoc = (Planet == ESkyburnProtocolPlanet::Haven)
		? FVector(1800.f, -2200.f, 80.f)
		: Base + FVector(400.f, 0.f, 80.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ASkyburnProtocolShipPawn* Ship = GetWorld()->SpawnActor<ASkyburnProtocolShipPawn>(ASkyburnProtocolShipPawn::StaticClass(), ShipLoc, FRotator::ZeroRotator, Params))
	{
		ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;
		if (ASkyburnProtocolPlayerState* PS = Player->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			ShipId = PS->GetOwnedShip();
		}
		Ship->ApplyShipId(ShipId);
		Ship->SetOwnerController(Player);
	}
}
