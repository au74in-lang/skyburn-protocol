// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolGameMode.h"
#include "Planets/Haven/HavenGameMode.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolHUD.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Ships/SkyburnProtocolParkedShip.h"
#include "World/GreyboxBootstrap.h"
#include "World/WorldLayoutActor.h"
#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Loot/HomesteadEconomyActors.h"
#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/WorldSiteMarker.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "SkyburnProtocol.h"
#include "EngineUtils.h"
#include "World/PlanetSkyRig.h"
#include "World/SkyburnProtocolEventManager.h"
#include "World/SkyburnProtocolHavenOutskirts.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "MaterialTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"
#include "Engine/StaticMesh.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "TimerManager.h"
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
	// Use the editable player Blueprint when it exists, so a spawned player matches the placed BP_SkyburnPlayer.
	if (UClass* PlayerBP = LoadClass<APawn>(nullptr, TEXT("/Game/Characters/BP_SkyburnPlayer.BP_SkyburnPlayer_C")))
	{
		DefaultPawnClass = PlayerBP;
	}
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
	ASkyburnProtocolEventManager::EnsureInWorld(GetWorld());
	if (Planet == ESkyburnProtocolPlanet::Haven)
	{
		ASkyburnProtocolHavenOutskirts::EnsureInWorld(GetWorld());
	}
	KeepSingleEnvironmentActors();
	PrepareHavenView();
	LogHavenActors();
	Super::StartPlay();
	SpawnHavenServices();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SpawnCheckTimer, this, &ASkyburnProtocolGameMode::RunSpawnCheck, 2.0f, false);
		auto SweepBlockoutMaterials = [](UWorld* SweepWorld)
		{
			if (!SweepWorld)
			{
				return;
			}
			const FString MapName = SweepWorld->GetMapName();
			const TCHAR* MatPath = TEXT("/Game/Art/PlanetEnv/Ashwake/Materials/M_Ashwake_Ruins.M_Ashwake_Ruins");
			if (MapName.Contains(TEXT("Homestead")))
			{
				MatPath = TEXT("/Game/Art/PlanetEnv/Homestead/Materials/M_Homestead_Architecture.M_Homestead_Architecture");
			}
			else if (MapName.Contains(TEXT("Haven")))
			{
				MatPath = TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR");
			}
			UMaterialInterface* Replacement = LoadObject<UMaterialInterface>(nullptr, MatPath);
			if (!Replacement)
			{
				Replacement = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			}
			if (!Replacement)
			{
				return;
			}
			int32 Fixed = 0;
			for (TActorIterator<AActor> It(SweepWorld); It; ++It)
			{
				AActor* Actor = *It;
				if (!Actor)
				{
					continue;
				}
				TArray<UMeshComponent*> Meshes;
				Actor->GetComponents<UMeshComponent>(Meshes);
				for (UMeshComponent* Mesh : Meshes)
				{
					if (!Mesh)
					{
						continue;
					}
					const int32 Num = Mesh->GetNumMaterials();
					for (int32 Index = 0; Index < Num; ++Index)
					{
						UMaterialInterface* Current = Mesh->GetMaterial(Index);
						const FString Name = Current ? Current->GetName() : FString(TEXT("None"));
						if (!Current || Name.Contains(TEXT("WorldGrid")) || Name.Contains(TEXT("DefaultMaterial")))
						{
							Mesh->SetMaterial(Index, Replacement);
							++Fixed;
						}
					}
				}
			}
			if (!MapName.Contains(TEXT("Haven")))
			{
				TArray<AActor*> ToRemove;
				for (TActorIterator<AActor> It(SweepWorld); It; ++It)
				{
					AActor* Actor = *It;
					if (Actor && Actor->GetActorNameOrLabel().StartsWith(TEXT("Haven_")))
					{
						ToRemove.Add(Actor);
					}
				}
				for (AActor* Actor : ToRemove)
				{
					Actor->Destroy();
				}
				UE_LOG(LogSkyburnProtocol, Log, TEXT("BLOCKOUTSWEEP removed haven markers %d"), ToRemove.Num());
			}
			UE_LOG(LogSkyburnProtocol, Log, TEXT("BLOCKOUTSWEEP map=%s fixed=%d"), *MapName, Fixed);
		};
		FTimerHandle BlockoutSweepEarly;
		FTimerHandle BlockoutSweepLate;
		World->GetTimerManager().SetTimer(BlockoutSweepEarly, FTimerDelegate::CreateLambda([World, SweepBlockoutMaterials]() { SweepBlockoutMaterials(World); }), 1.0f, false);
		World->GetTimerManager().SetTimer(BlockoutSweepLate, FTimerDelegate::CreateLambda([World, SweepBlockoutMaterials]() { SweepBlockoutMaterials(World); }), 4.0f, false);
	}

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

	TArray<AActor*> ExistingNpcs;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASkyburnProtocolQuestNPC::StaticClass(), ExistingNpcs);
	TArray<AActor*> ExistingVendors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASkyburnProtocolCosmeticsVendor::StaticClass(), ExistingVendors);
	ExistingNpcs.Append(ExistingVendors);
	for (AActor* Existing : ExistingNpcs)
	{
		if (Existing)
		{
			Existing->Destroy();
		}
	}

	const FVector MiraLoc(1100.f, -1550.f, 89.f);
	const FVector OrrinLoc(1100.f, -2850.f, 89.f);
	const FVector ShopLoc(2200.f, -3600.f, 89.f);

	if (ASkyburnProtocolQuestNPC* Mira = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), MiraLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Mira->NPCId = TEXT("mira");
		Mira->DisplayName = FText::FromString(TEXT("Mira Quill"));
		Mira->ApplyAppearance();
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HUB npc=MiraQuill at %s"), *MiraLoc.ToCompactString());
	}
	if (ASkyburnProtocolQuestNPC* Orrin = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), OrrinLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Orrin->NPCId = TEXT("orrin");
		Orrin->DisplayName = FText::FromString(TEXT("Orrin Bell"));
		Orrin->ApplyAppearance();
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HUB npc=OrrinBell at %s"), *OrrinLoc.ToCompactString());
	}
	GetWorld()->SpawnActor<ASkyburnProtocolCosmeticsVendor>(ASkyburnProtocolCosmeticsVendor::StaticClass(), ShopLoc, FRotator(0.f, 180.f, 0.f), Params);

	const FName GearIds[] = { TEXT("armor-1"), TEXT("armor-2"), TEXT("armor-4"), TEXT("armor-5"), TEXT("plate"), TEXT("rig-2") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(GearIds); ++i)
	{
		const FVector GearLoc = ShopLoc + FVector(180.f, -80.f + i * 70.f, 0.f);
		if (AHavenGearVendorActor* Gear = GetWorld()->SpawnActor<AHavenGearVendorActor>(AHavenGearVendorActor::StaticClass(), GearLoc, FRotator(0.f, 180.f, 0.f), Params))
		{
			Gear->ItemId = GearIds[i];
		}
	}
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
		float PlazaTop = 0.f;
		bool bFoundPlaza = false;
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			if (*It && (*It)->GetActorNameOrLabel().Contains(TEXT("PlayGround")))
			{
				PlazaTop = (*It)->GetComponentsBoundingBox(true).Max.Z;
				bFoundPlaza = true;
				break;
			}
		}
		if (bFoundPlaza)
		{
			ClearTransform.SetLocation(FVector(Probe.X, Probe.Y, PlazaTop + SkyburnProtocolConstants::CharacterCapsuleHalfHeight));
			UE_LOG(LogSkyburnProtocol, Log, TEXT("SPAWNSURFACE plazaTop=%.1f pawnZ=%.1f"), PlazaTop, ClearTransform.GetLocation().Z);
			FHitResult SurfaceHit;
			if (TraceWalkableFloor(FVector(Probe.X, Probe.Y, PlazaTop + 400.f), PlazaTop + 400.f, SurfaceHit))
			{
				UE_LOG(LogSkyburnProtocol, Log, TEXT("SPAWNSURFACE highest=%s z=%.1f"),
					SurfaceHit.GetActor() ? *SurfaceHit.GetActor()->GetName() : TEXT("none"),
					SurfaceHit.ImpactPoint.Z);
			}
		}
		else if (TraceWalkableFloor(Probe + FVector(0.f, 0.f, 200.f), Probe.Z + 40.f, FloorHit))
		{
			ClearTransform.SetLocation(FVector(Probe.X, Probe.Y, FloorHit.ImpactPoint.Z + 89.f + 5.f));
			UE_LOG(LogSkyburnProtocol, Log, TEXT("SPAWNSURFACE hit=%s z=%.1f"), FloorHit.GetActor() ? *FloorHit.GetActor()->GetName() : TEXT("none"), FloorHit.ImpactPoint.Z);
		}
	}
	const float Radius = 42.f;
	const float HalfHeight = 92.f;
	auto IsWalkableFloor = [](const AActor* Actor) -> bool
	{
		if (!Actor)
		{
			return false;
		}
		const FString Label = Actor->GetActorNameOrLabel();
		return Label.Contains(TEXT("PlayGround")) || Label.Contains(TEXT("HangarFloor")) || Label.Contains(TEXT("Floor"));
	};
	auto Blocked = [&](const FVector& Location) -> bool
	{
		TArray<FOverlapResult> Hits;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolSpawnSweep), false);
		World->OverlapMultiByChannel(Hits, Location + FVector(0.f, 0.f, 2.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight), Params);
		for (const FOverlapResult& Hit : Hits)
		{
			if (Hit.bBlockingHit && Hit.GetActor() && !IsWalkableFloor(Hit.GetActor()))
			{
				return true;
			}
		}
		return false;
	};

	if (Blocked(ClearTransform.GetLocation()))
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams OverlapParams(SCENE_QUERY_STAT(SkyburnProtocolSpawnOverlap), false);
		World->OverlapMultiByChannel(Overlaps, ClearTransform.GetLocation(), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius, HalfHeight), OverlapParams);
		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (AActor* OverlapActor = Overlap.GetActor())
			{
				if (IsWalkableFloor(OverlapActor))
				{
					continue;
				}
				UE_LOG(LogSkyburnProtocol, Warning, TEXT("SPAWNOVERLAP %s at %s"), *OverlapActor->GetName(), *OverlapActor->GetActorLocation().ToCompactString());
				OverlapActor->AddActorWorldOffset(FVector(400.f, 0.f, 0.f));
			}
		}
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
	// Keep local (bounded) post-process volumes such as the casino and hangar exposure volumes.
	// Only extra unbound global volumes are removed.
	{
		TArray<AActor*> FoundPP;
		UGameplayStatics::GetAllActorsOfClass(World, APostProcessVolume::StaticClass(), FoundPP);
		bool bKeptUnbound = false;
		for (AActor* Actor : FoundPP)
		{
			APostProcessVolume* PP = Cast<APostProcessVolume>(Actor);
			if (!PP || !PP->bUnbound)
			{
				continue;
			}
			if (!bKeptUnbound)
			{
				bKeptUnbound = true;
				continue;
			}
			PP->Destroy();
		}
	}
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
	if (bHit && FMath::Abs(Gap) > 10.f)
	{
		UE_LOG(LogSkyburnProtocol, Warning, TEXT("SPAWNSURFACE standingGap=%.1f hitActor=%s hitZ=%.1f pawnZ=%.1f"),
			Gap, FloorHit.GetActor() ? *FloorHit.GetActor()->GetName() : TEXT("none"), FloorHit.ImpactPoint.Z, Loc.Z);
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == Pawn)
		{
			continue;
		}
		const FBox Bounds = Actor->GetComponentsBoundingBox(true);
		if (Loc.X < Bounds.Min.X || Loc.X > Bounds.Max.X || Loc.Y < Bounds.Min.Y || Loc.Y > Bounds.Max.Y)
		{
			continue;
		}
		if (Bounds.Max.Z > 40.f && Bounds.Max.Z < 180.f)
		{
			UE_LOG(LogSkyburnProtocol, Warning, TEXT("SPAWNSURFACE underPawn %s top=%.1f"), *Actor->GetName(), Bounds.Max.Z);
		}
	}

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

	// Authored maps (L_Haven_Island) already place the hangar, lights and signs. Only clear the
	// editor-only parked Skiff preview so the GameMode ship is the single Skiff on pad I-01.
	for (TActorIterator<AWorldLayoutActor> It(World); It; ++It)
	{
		if (*It && (*It)->bAuthoredMap)
		{
			for (TActorIterator<ASkyburnProtocolParkedShip> PIt(World); PIt; ++PIt)
			{
				if (*PIt) { (*PIt)->Destroy(); }
			}
			for (TActorIterator<AStaticMeshActor> MIt(World); MIt; ++MIt)
			{
				if (*MIt && (*MIt)->GetActorNameOrLabel().Contains(TEXT("ParkedLoanSkiff"))) { (*MIt)->Destroy(); }
			}
			return;
		}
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

		const bool bOnViewAxis = FMath::Abs(Center.Y - Spawn.Y) < 900.f && Center.X > Spawn.X + 200.f && Center.X < Spawn.X + 7000.f;
		const bool bWide = Extent.Y > 300.f && Extent.Z > 150.f;
		const bool bPlaza = Actor->GetActorNameOrLabel().Contains(TEXT("PlayGround")) || Actor->GetActorNameOrLabel().Contains(TEXT("TerrainOuter")) || Actor->GetActorNameOrLabel().Contains(TEXT("HangarFloor"));
		if (bOnViewAxis && bWide && !bPlaza && Center.X < 4500.f && !Actor->GetActorNameOrLabel().Contains(TEXT("Hangar")))
		{
			UE_LOG(LogSkyburnProtocol, Warning, TEXT("HAVENVIEW hiding view blocker %s width=%.0f"), *Actor->GetName(), Extent.Y * 2.f);
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
		}

		const FString Label = Actor->GetActorNameOrLabel();
		const bool bWall = Label.Contains(TEXT("Wall")) || Label.Contains(TEXT("Pillar"));
		const bool bRoof = Label.Contains(TEXT("Roof")) || Label.Contains(TEXT("Ceiling"));
		const bool bDeck = Label.Contains(TEXT("PlayGround")) || Label.Contains(TEXT("Floor"));
		if (bDeck || bWall || bRoof)
		{
			const TCHAR* InstancePath = bDeck
				? TEXT("/Game/Materials/MI_StationDeck.MI_StationDeck")
				: (bRoof ? TEXT("/Game/Materials/MI_StationCeiling.MI_StationCeiling") : TEXT("/Game/Materials/MI_StationWall.MI_StationWall"));
			const TCHAR* TexturePath = bDeck
				? TEXT("/Game/Models/Textures/T_StationFloor_BC.T_StationFloor_BC")
				: (bRoof ? TEXT("/Game/Models/Textures/T_StationCeiling_BC.T_StationCeiling_BC") : TEXT("/Game/Models/Textures/T_StationWall_BC.T_StationWall_BC"));
			UMaterialInterface* Instance = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, InstancePath, nullptr, LOAD_NoWarn | LOAD_Quiet));
			UTexture* Bound = nullptr;
			if (Instance)
			{
				Instance->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor")), Bound);
			}
			UTexture* SourceTex = Cast<UTexture>(StaticLoadObject(UTexture::StaticClass(), nullptr, TexturePath, nullptr, LOAD_NoWarn | LOAD_Quiet));
			if (Instance && Bound)
			{
				Mesh->SetMaterial(0, Instance);
			}
			else
			{
				UMaterialInterface* Fallback = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet));
				if (UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0, Fallback ? Fallback : Instance))
				{
					const FLinearColor Tint = bDeck ? FLinearColor(0.08f, 0.09f, 0.10f) : (bRoof ? FLinearColor(0.22f, 0.23f, 0.24f) : FLinearColor(0.45f, 0.46f, 0.48f));
					MID->SetVectorParameterValue(TEXT("Color"), Tint);
					MID->SetVectorParameterValue(TEXT("BaseColorTint"), Tint);
					if (SourceTex)
					{
						MID->SetTextureParameterValue(TEXT("BaseColor"), SourceTex);
					}
				}
			}
			if (bDeck && Label.Contains(TEXT("PlayGround")))
			{
				UE_LOG(LogSkyburnProtocol, Log, TEXT("MAT plaza=%s bound=%d tex=%s"),
					Instance ? *Instance->GetName() : TEXT("fallback"),
					Bound ? 1 : 0,
					SourceTex ? *SourceTex->GetName() : TEXT("missing"));
			}
		}

		if (Label.Contains(TEXT("Hangar")))
		{
			UMaterialInterface* HangarMat = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Game/Materials/MI_HangarMetal.MI_HangarMetal"), nullptr, LOAD_NoWarn | LOAD_Quiet));
			if (!HangarMat)
			{
				HangarMat = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn | LOAD_Quiet));
			}
			if (HangarMat)
			{
				if (UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0, HangarMat))
				{
					const FLinearColor Metal = Label.Contains(TEXT("Roof")) ? FLinearColor(0.28f, 0.29f, 0.30f) : FLinearColor(0.38f, 0.39f, 0.40f);
					MID->SetVectorParameterValue(TEXT("Color"), Metal);
					MID->SetVectorParameterValue(TEXT("BaseColorTint"), Metal);
					MID->SetScalarParameterValue(TEXT("Metallic"), 0.78f);
					MID->SetScalarParameterValue(TEXT("Roughness"), 0.42f);
				}
				UE_LOG(LogSkyburnProtocol, Log, TEXT("MAT hangar=%s %s"), *Label, *HangarMat->GetName());
			}
		}

		if (Label.Contains(TEXT("HangarFloor")))
		{
			Actor->SetActorLocation(FVector(2400.f, -2200.f, 8.f));
			Actor->SetActorScale3D(FVector(20.f, 16.f, 0.2f));
		}
		else if (Label.Contains(TEXT("HangarWall_L")))
		{
			Actor->SetActorLocation(FVector(2400.f, -2980.f, 350.f));
			Actor->SetActorRotation(FRotator::ZeroRotator);
			Actor->SetActorScale3D(FVector(20.f, 0.4f, 7.f));
		}
		else if (Label.Contains(TEXT("HangarWall_R")))
		{
			Actor->SetActorLocation(FVector(2400.f, -1420.f, 350.f));
			Actor->SetActorRotation(FRotator::ZeroRotator);
			Actor->SetActorScale3D(FVector(20.f, 0.4f, 7.f));
		}
		else if (Label.Contains(TEXT("HangarWall_Back")))
		{
			Actor->SetActorLocation(FVector(3380.f, -2200.f, 350.f));
			Actor->SetActorRotation(FRotator::ZeroRotator);
			Actor->SetActorScale3D(FVector(0.4f, 16.f, 7.f));
		}
		else if (Label.Contains(TEXT("HangarPillar_L")))
		{
			Actor->SetActorLocation(FVector(1420.f, -2980.f, 350.f));
			Actor->SetActorScale3D(FVector(0.5f, 0.5f, 7.f));
		}
		else if (Label.Contains(TEXT("HangarPillar_R")))
		{
			Actor->SetActorLocation(FVector(1420.f, -1420.f, 350.f));
			Actor->SetActorScale3D(FVector(0.5f, 0.5f, 7.f));
		}
		if (Label.Contains(TEXT("HangarRoof")))
		{
			Actor->SetActorLocation(FVector(2400.f, -2200.f, 712.f));
			Actor->SetActorRotation(FRotator::ZeroRotator);
			Actor->SetActorScale3D(FVector(20.f, 16.f, 0.24f));
		}
	}

	for (TActorIterator<AWorldSiteMarker> It(World); It; ++It)
	{
		AWorldSiteMarker* Marker = *It;
		if (!Marker)
		{
			continue;
		}
		const FBox Bounds = Marker->GetComponentsBoundingBox(true);
		const FVector Extent = Bounds.GetExtent();
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HAVENVIEW marker %s extent=(%.0f,%.0f,%.0f)"), *Marker->GetName(), Extent.X, Extent.Y, Extent.Z);
		if (Extent.Z > 80.f || Marker->Kind == ESkyburnProtocolWorldSiteKind::Hangar || Marker->Kind == ESkyburnProtocolWorldSiteKind::QuestNpc || Marker->Kind == ESkyburnProtocolWorldSiteKind::Casino)
		{
			Marker->SetActorHiddenInGame(true);
			Marker->SetActorEnableCollision(false);
			UE_LOG(LogSkyburnProtocol, Warning, TEXT("HAVENVIEW hiding marker volume %s"), *Marker->GetName());
		}
	}

	for (TActorIterator<ASkyburnProtocolParkedShip> It(World); It; ++It)
	{
		if (*It)
		{
			UE_LOG(LogSkyburnProtocol, Log, TEXT("SHIP removing duplicate parked actor %s"), *(*It)->GetName());
			(*It)->Destroy();
		}
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (*It && (*It)->GetActorNameOrLabel().Contains(TEXT("ParkedLoanSkiff")))
		{
			(*It)->Destroy();
		}
	}

	const FVector LightLocs[] = {
		FVector(1900.f, -2200.f, 640.f),
		FVector(2400.f, -2600.f, 640.f),
		FVector(2400.f, -1800.f, 640.f),
		FVector(3000.f, -2200.f, 640.f),
		FVector(3200.f, -2700.f, 520.f),
		FVector(3200.f, -1700.f, 520.f),
	};
	const FLinearColor LightColors[] = {
		FLinearColor(1.f, 0.84f, 0.62f),
		FLinearColor(0.72f, 0.84f, 1.f),
		FLinearColor(1.f, 0.84f, 0.62f),
		FLinearColor(0.72f, 0.84f, 1.f),
		FLinearColor(1.f, 0.84f, 0.62f),
		FLinearColor(0.72f, 0.84f, 1.f),
	};
	for (int32 Index = 0; Index < 6; ++Index)
	{
		if (APointLight* Light = World->SpawnActor<APointLight>(APointLight::StaticClass(), LightLocs[Index], FRotator::ZeroRotator))
		{
			if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Light->GetLightComponent()))
			{
				Comp->SetIntensity(45000.f);
				Comp->SetLightColor(LightColors[Index]);
				Comp->SetAttenuationRadius(1400.f);
				Comp->SetCastShadows(false);
			}
		}
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			if (AStaticMeshActor* Fixture = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), LightLocs[Index] + FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator))
			{
				Fixture->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Fixture->SetActorScale3D(FVector(1.6f, 0.35f, 0.08f));
				Fixture->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
				{
					if (UMaterialInstanceDynamic* MID = Fixture->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0, Base))
					{
						MID->SetVectorParameterValue(TEXT("Color"), LightColors[Index]);
					}
				}
			}
		}
	}
	if (APointLight* Fill = World->SpawnActor<APointLight>(APointLight::StaticClass(), FVector(1800.f, -2200.f, 220.f), FRotator::ZeroRotator))
	{
		if (UPointLightComponent* FillComp = Cast<UPointLightComponent>(Fill->GetLightComponent()))
		{
			FillComp->SetIntensity(28000.f);
			FillComp->SetLightColor(FLinearColor(1.f, 0.95f, 0.88f));
			FillComp->SetAttenuationRadius(1600.f);
			FillComp->SetCastShadows(false);
		}
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (*It && (*It)->GetLightComponent())
		{
			(*It)->GetLightComponent()->SetIntensity(2.2f);
		}
	}
	UE_LOG(LogSkyburnProtocol, Log, TEXT("HUB hangar lights on"));

	if (AStaticMeshActor* Neon = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(2200.f, -600.f, 340.f), FRotator::ZeroRotator))
	{
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			Neon->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}
		Neon->SetActorScale3D(FVector(0.15f, 4.2f, 0.7f));
		Neon->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			if (UMaterialInstanceDynamic* MID = Neon->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0, Base))
			{
				MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.15f, 0.85f, 1.f));
			}
		}
	}
	if (ATextRenderActor* Sign = World->SpawnActor<ATextRenderActor>(ATextRenderActor::StaticClass(), FVector(2180.f, -600.f, 360.f), FRotator(0.f, 180.f, 0.f)))
	{
		if (UTextRenderComponent* Text = Sign->GetTextRender())
		{
			Text->SetText(FText::FromString(TEXT("NEON WAKE")));
			Text->SetTextRenderColor(FColor(80, 230, 255));
			Text->SetWorldSize(72.f);
			Text->SetHorizontalAlignment(EHTA_Center);
		}
		UE_LOG(LogSkyburnProtocol, Log, TEXT("HUB neon sign NEON WAKE"));
	}

	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		for (int32 Line = 0; Line < 4; ++Line)
		{
			const FVector Loc(400.f + Line * 500.f, -2200.f, 2.f);
			if (AStaticMeshActor* Stripe = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Loc, FRotator::ZeroRotator))
			{
				Stripe->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Stripe->SetActorScale3D(FVector(0.18f, 8.f, 0.02f));
				Stripe->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
				{
					if (UMaterialInstanceDynamic* MID = Stripe->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0, Base))
					{
						MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.78f, 0.12f));
					}
				}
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
	FVector ShipLoc = (Planet == ESkyburnProtocolPlanet::Haven)
		? FVector(2400.f, -2200.f, 560.f)
		: Base + FVector(650.f, 0.f, 200.f);
	// Trace down to land flush on pad I-01 or planet landing pad
	if (UWorld* World = GetWorld())
	{
		FHitResult PadHit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(SpawnStarterShipPad), false);
		if (Pawn) { Q.AddIgnoredActor(Pawn); }
		const FVector Start(ShipLoc.X, ShipLoc.Y, ShipLoc.Z + 1200.f);
		const FVector End(ShipLoc.X, ShipLoc.Y, ShipLoc.Z - 2000.f);
		if (World->LineTraceSingleByChannel(PadHit, Start, End, ECC_WorldStatic, Q))
		{
			ShipLoc.Z = PadHit.ImpactPoint.Z + 110.f;
		}
	}
	bool bHavenPadSpawn = false;
	FName HavenPadId;
	if (AHavenGameMode* Haven = Cast<AHavenGameMode>(this))
	{
		FVector PadLocation;
		if (Haven->GetSpawnPad(NAME_None, PadLocation, HavenPadId))
		{
			ShipLoc = PadLocation + FVector(0.f, 0.f, 110.f);
			bHavenPadSpawn = true;
		}
	}

	const FRotator ShipRot = (Planet == ESkyburnProtocolPlanet::Haven) ? FRotator(0.f, -90.f, 0.f) : FRotator(0.f, 0.f, 0.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = bHavenPadSpawn
		? ESpawnActorCollisionHandlingMethod::AlwaysSpawn
		: ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ASkyburnProtocolShipPawn* Ship = GetWorld()->SpawnActor<ASkyburnProtocolShipPawn>(ASkyburnProtocolShipPawn::StaticClass(), ShipLoc, ShipRot, Params))
	{
		ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;
		if (ASkyburnProtocolPlayerState* PS = Player->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			ShipId = PS->GetOwnedShip();
		}
		Ship->ApplyShipId(ShipId);
		Ship->SetOwnerController(Player);
		if (bHavenPadSpawn)
		{
			Ship->SetOwner(Player);
			Ship->Tags.Add(HavenPadId);
			UE_LOG(LogTemp, Log, TEXT("HAVEN PADS starter ship on %s"), *HavenPadId.ToString());
		}
		UE_LOG(LogSkyburnProtocol, Log, TEXT("SHIP single Loan Skiff at %s"), *Ship->GetActorLocation().ToCompactString());
	}
}

namespace
{
	ASkyburnProtocolCharacter* DebugPawn(UWorld* World)
	{
		APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		return Cast<ASkyburnProtocolCharacter>(Pawn);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GSkyburnDamageCommand(
	TEXT("SkyburnDamage"),
	TEXT("Apply zone damage to the local player. Usage: SkyburnDamage head|chest|limb <amount>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		ASkyburnProtocolCharacter* Character = DebugPawn(World);
		if (!Character || Args.Num() < 2)
		{
			return;
		}
		ESkyburnProtocolHitZone Zone = ESkyburnProtocolHitZone::Chest;
		if (Args[0].Equals(TEXT("head"), ESearchCase::IgnoreCase)) Zone = ESkyburnProtocolHitZone::Head;
		else if (Args[0].Equals(TEXT("limb"), ESearchCase::IgnoreCase) || Args[0].Equals(TEXT("arms"), ESearchCase::IgnoreCase) || Args[0].Equals(TEXT("legs"), ESearchCase::IgnoreCase)) Zone = ESkyburnProtocolHitZone::Limb;
		USkyburnProtocolCombatLibrary::ApplyZonedDamageForced(Character, FCString::Atof(*Args[1]), Zone, Character);
	}));

static FAutoConsoleCommandWithWorldAndArgs GSkyburnGiveVestCommand(
	TEXT("SkyburnGiveVest"),
	TEXT("Equip a fully plated vest. Usage: SkyburnGiveVest <1-4>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		ASkyburnProtocolCharacter* Character = DebugPawn(World);
		if (!Character || !Character->GetInventory() || Args.Num() < 1)
		{
			return;
		}
		Character->GetInventory()->GrantVest(FCString::Atoi(*Args[0]));
	}));

static FAutoConsoleCommandWithWorldAndArgs GSkyburnGivePlatesCommand(
	TEXT("SkyburnGivePlates"),
	TEXT("Give armor plates. Usage: SkyburnGivePlates <n>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		ASkyburnProtocolCharacter* Character = DebugPawn(World);
		if (!Character || !Character->GetInventory() || Args.Num() < 1)
		{
			return;
		}
		FSkyburnProtocolItemStack Stack;
		Stack.ItemId = TEXT("plate");
		Stack.Quantity = FMath::Clamp(FCString::Atoi(*Args[0]), 1, 20);
		Character->GetInventory()->AddItem(Stack);
	}));

static FAutoConsoleCommandWithWorldAndArgs GSkyburnGiveRigCommand(
	TEXT("SkyburnGiveRig"),
	TEXT("Equip a rig that unlocks gear slots. Usage: SkyburnGiveRig <1-4>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		ASkyburnProtocolCharacter* Character = DebugPawn(World);
		if (!Character || !Character->GetInventory() || Args.Num() < 1)
		{
			return;
		}
		Character->GetInventory()->GrantRig(FCString::Atoi(*Args[0]));
	}));

static FAutoConsoleCommandWithWorldAndArgs GSkyburnStartEventCommand(
	TEXT("SkyburnStartEvent"),
	TEXT("Start a world event. Usage: SkyburnStartEvent heist|raid"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 1)
		{
			return;
		}
		if (ASkyburnProtocolEventManager* Events = ASkyburnProtocolEventManager::EnsureInWorld(World))
		{
			Events->StartEvent(FName(*Args[0]), true);
		}
	}));
