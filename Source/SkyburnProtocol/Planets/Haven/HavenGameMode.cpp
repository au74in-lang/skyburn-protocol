// Copyright Skyburn Protocol. All Rights Reserved.

#include "Planets/Haven/HavenGameMode.h"
#include "GameFramework/GameSession.h"
#include "EngineUtils.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "GameFramework/PlayerController.h"
#include "World/WorldSiteMarker.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

AHavenGameMode::AHavenGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (GameSession)
	{
		GameSession->MaxPlayers = HavenMaxPlayers;
	}
}

void AHavenGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (GameSession)
	{
		GameSession->MaxPlayers = HavenMaxPlayers;
	}
	CacheCircularHangarGate();
	RefreshPadRegistry();
}

void AHavenGameMode::ConfigurePlanetRules()
{
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::CacheCircularHangarGate()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor) continue;
		const FString Label = Actor->GetActorNameOrLabel();
		if (Label == TEXT("HI_RoundDome_DoorLeaf_L"))
		{
			GateLeafLeft = Actor;
		}
		else if (Label == TEXT("HI_RoundDome_DoorLeaf_R"))
		{
			GateLeafRight = Actor;
		}
	}
}

void AHavenGameMode::UpdateCircularHangarGate(float DeltaSeconds)
{
	if (!GateLeafLeft.IsValid() || !GateLeafRight.IsValid())
	{
		return;
	}
	const FVector DomeCenter(2400.f, -2200.f, 422.f);
	const FVector EastGateCenter(8400.f, -2200.f, 977.f);
	bool bShouldOpen = false;

	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APlayerController* PC = It->Get())
			{
				if (const APawn* Pawn = PC->GetPawn())
				{
					const FVector Loc = Pawn->GetActorLocation();
					if (FVector::Dist2D(Loc, DomeCenter) < 6800.f || FVector::Dist2D(Loc, EastGateCenter) < 7500.f)
					{
						bShouldOpen = true;
						break;
					}
				}
			}
		}
		if (!bShouldOpen)
		{
			for (TActorIterator<ASkyburnProtocolShipPawn> It(World); It; ++It)
			{
				if (const ASkyburnProtocolShipPawn* Ship = *It)
				{
					const FVector Loc = Ship->GetActorLocation();
					if (FVector::Dist2D(Loc, EastGateCenter) < 7500.f && !Ship->IsLanded())
					{
						bShouldOpen = true;
						break;
					}
				}
			}
		}
	}

	const float TargetAlpha = bShouldOpen ? 1.f : 0.f;
	GateOpenAlpha = FMath::FInterpTo(GateOpenAlpha, TargetAlpha, DeltaSeconds, 2.2f);
	// Curved sliding leaves rotate +-45 deg around the circular dome center (replaces vertical lift).
	GateLeafLeft->SetActorRotation(FRotator(0.f, 45.f * GateOpenAlpha, 0.f));
	GateLeafRight->SetActorRotation(FRotator(0.f, -45.f * GateOpenAlpha, 0.f));
}

void AHavenGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCircularHangarGate(DeltaSeconds);
}

void AHavenGameMode::RefreshPadRegistry()
{
	PadRegistry.Reset();
	UWorld* World=GetWorld();
	if (!World) return;

	TMap<FName,AWorldSiteMarker*> Markers;
	for (TActorIterator<AWorldSiteMarker> It(World); It; ++It)
	{
		if (*It) Markers.Add(It->MarkerId,*It);
	}
	for (int32 Index=0; Index<HavenMaxPlayers; ++Index)
	{
		const FString Id=Index<10
			? FString::Printf(TEXT("I-%02d"),Index+1)
			: FString::Printf(TEXT("O-%02d"),Index-9);
		AWorldSiteMarker* Marker=Markers.FindRef(FName(*(TEXT("Haven_Pad_")+Id)));
		if (!Marker) continue;

		// Markers are authored 15 cm above the base of their flight deck.
		FVector Location=Marker->GetActorLocation()-FVector(0.f,0.f,15.f);
		FHitResult Hit;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(HavenPadRegistry),false);
		for (TActorIterator<ASkyburnProtocolShipPawn> Ship(World); Ship; ++Ship)
		{
			Query.AddIgnoredActor(*Ship);
		}
		for (FConstPlayerControllerIterator It=World->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APlayerController* PC=It->Get())
			{
				if (APawn* Pawn=PC->GetPawn()) Query.AddIgnoredActor(Pawn);
			}
		}
		if (World->LineTraceSingleByChannel(Hit,Location+FVector(0,0,100),Location-FVector(0,0,100),ECC_WorldStatic,Query))
		{
			Location.Z=Hit.ImpactPoint.Z;
		}
		else
		{
			Location.Z+=1.f;
		}
		PadRegistry.Add(FName(*Id),Location);
	}
	UE_LOG(LogTemp,Log,TEXT("HAVEN PADS registered=%d maxPlayers=%d"),PadRegistry.Num(),HavenMaxPlayers);
}

bool AHavenGameMode::GetPadLocation(FName PadId,FVector& OutLocation) const
{
	if (const FVector* Location=PadRegistry.Find(PadId))
	{
		OutLocation=*Location;
		return true;
	}
	return false;
}

bool AHavenGameMode::GetSpawnPad(FName RequestedPad,FVector& OutLocation,FName& OutPadId)
{
	RefreshPadRegistry();
	if (!RequestedPad.IsNone())
	{
		OutPadId=FName(*RequestedPad.ToString().ToUpper());
		return GetPadLocation(OutPadId,OutLocation);
	}
	for (int32 Index=0; Index<HavenMaxPlayers; ++Index)
	{
		const FName Id(*(Index<10
			? FString::Printf(TEXT("I-%02d"),Index+1)
			: FString::Printf(TEXT("O-%02d"),Index-9)));
		FVector Location;
		if (!GetPadLocation(Id,Location)) continue;
		bool bOccupied=false;
		for (TActorIterator<ASkyburnProtocolShipPawn> It(GetWorld()); It; ++It)
		{
			if (*It && FVector::Dist2D(It->GetActorLocation(),Location)<800.f)
			{
				bOccupied=true;
				break;
			}
		}
		if (!bOccupied)
		{
			OutLocation=Location;
			OutPadId=Id;
			return true;
		}
	}
	OutPadId=FName(TEXT("I-01"));
	return GetPadLocation(OutPadId,OutLocation);
}

bool AHavenGameMode::RespawnPlayerShipOnPad(APlayerController* Player,FName PadId)
{
	if (!HasAuthority() || !Player || Cast<ASkyburnProtocolShipPawn>(Player->GetPawn())) return false;
	FVector Location;
	FName Id;
	if (!GetSpawnPad(PadId,Location,Id) || PadId.IsNone()) return false;
	for (TActorIterator<ASkyburnProtocolShipPawn> It(GetWorld()); It; ++It)
	{
		if (*It && It->GetOwner()==Player)
		{
			if (It->HasPilot()) return false;
		}
	}
	for (TActorIterator<ASkyburnProtocolShipPawn> It(GetWorld()); It; ++It)
	{
		if (*It && (It->GetOwner()==Player || GetWorld()->GetNumPlayerControllers()==1))
		{
			if (It->HasPilot()) return false;
			It->Destroy();
		}
	}
	float SpawnYaw=-90.f;
	for (TActorIterator<AWorldSiteMarker> It(GetWorld()); It; ++It)
	{
		if (*It && It->MarkerId==FName(*(TEXT("Haven_Pad_")+Id.ToString())))
		{
			SpawnYaw=It->GetActorRotation().Yaw;
			break;
		}
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASkyburnProtocolShipPawn* Ship=GetWorld()->SpawnActor<ASkyburnProtocolShipPawn>(
		ASkyburnProtocolShipPawn::StaticClass(),Location+FVector(0,0,110),FRotator(0.f,SpawnYaw,0.f),Params))
	{
		Ship->SetOwner(Player);
		Ship->ApplyShipId(ESkyburnProtocolShipId::LoanSkiff);
		Ship->SetOwnerController(Player);
		Ship->Tags.Add(Id);
		UE_LOG(LogTemp,Log,TEXT("HAVEN PADS respawn %s ship at %s"),*Id.ToString(),*Ship->GetActorLocation().ToCompactString());
		return true;
	}
	return false;
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs GHavenSpawnOnPad(
	TEXT("Haven.SpawnOnPad"),
	TEXT("Dev only. Respawn the local player's ship centered on a Haven pad. Usage: Haven.SpawnOnPad I-01..I-10|O-01..O-14"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
	{
		if (!World || Args.Num()<1) return;
		if (AHavenGameMode* GM=World->GetAuthGameMode<AHavenGameMode>())
		{
			GM->RespawnPlayerShipOnPad(World->GetFirstPlayerController(),FName(*Args[0]));
		}
	}));
#endif
