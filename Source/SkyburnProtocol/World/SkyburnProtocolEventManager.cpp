// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/SkyburnProtocolEventManager.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

ASkyburnProtocolEventManager::ASkyburnProtocolEventManager()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
}

void ASkyburnProtocolEventManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASkyburnProtocolEventManager, bEventActive);
	DOREPLIFETIME(ASkyburnProtocolEventManager, ActiveEventId);
	DOREPLIFETIME(ASkyburnProtocolEventManager, ActiveTitle);
	DOREPLIFETIME(ASkyburnProtocolEventManager, AnnouncedLocation);
	DOREPLIFETIME(ASkyburnProtocolEventManager, AnnouncedRadius);
	DOREPLIFETIME(ASkyburnProtocolEventManager, TimeRemaining);
	DOREPLIFETIME(ASkyburnProtocolEventManager, bDebugTest);
	DOREPLIFETIME(ASkyburnProtocolEventManager, bLocalFight);
}

ASkyburnProtocolEventManager* ASkyburnProtocolEventManager::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ASkyburnProtocolEventManager> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

ASkyburnProtocolEventManager* ASkyburnProtocolEventManager::EnsureInWorld(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	if (ASkyburnProtocolEventManager* Existing = Get(World))
	{
		return Existing;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<ASkyburnProtocolEventManager>(ASkyburnProtocolEventManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

void ASkyburnProtocolEventManager::BuildDefaultDefs()
{
	if (EventDefs.Num() > 0)
	{
		return;
	}

	FSkyburnProtocolWorldEventDef Heist;
	Heist.EventId = TEXT("heist");
	Heist.DisplayName = FText::FromString(TEXT("BANK HEIST"));
	Heist.Detail = FText::FromString(TEXT("Ashwake Central Vault"));
	Heist.DurationSeconds = 90.f;
	Heist.RadiusCm = 18000.f;
	Heist.bSpawnRaiders = false;
	EventDefs.Add(Heist);

	FSkyburnProtocolWorldEventDef Raid;
	Raid.EventId = TEXT("raid");
	Raid.DisplayName = FText::FromString(TEXT("RAID IN PROGRESS"));
	Raid.Detail = FText::FromString(TEXT("Skyburns are hitting a base"));
	Raid.DurationSeconds = 80.f;
	Raid.RadiusCm = 22000.f;
	Raid.bSpawnRaiders = true;
	EventDefs.Add(Raid);
}

void ASkyburnProtocolEventManager::BeginPlay()
{
	Super::BeginPlay();
	BuildDefaultDefs();
	IntervalRemaining = 18.f;
}

ESkyburnProtocolPlanet ASkyburnProtocolEventManager::CurrentPlanet() const
{
	if (const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		return GS->GetCurrentPlanet();
	}
	return ESkyburnProtocolPlanet::Haven;
}

const FSkyburnProtocolWorldEventDef* ASkyburnProtocolEventManager::FindDef(FName EventId) const
{
	return EventDefs.FindByPredicate([EventId](const FSkyburnProtocolWorldEventDef& Def) { return Def.EventId == EventId; });
}

FVector ASkyburnProtocolEventManager::PickLocation(const FSkyburnProtocolWorldEventDef& Def) const
{
	const ESkyburnProtocolPlanet Planet = CurrentPlanet();
	FVector Base = FVector::ZeroVector;
	if (Def.EventId == TEXT("heist"))
	{
		Base = Planet == ESkyburnProtocolPlanet::Homestead ? FVector(0.f, 0.f, 80.f) : FVector(1400.f, 0.f, 80.f);
	}
	else
	{
		Base = Planet == ESkyburnProtocolPlanet::Homestead ? FVector(400.f, 600.f, 80.f) : FVector(-400.f, -8400.f, 80.f);
	}

	// Announce a fuzzy center, not the exact fight spot.
	const float Jitter = FMath::FRandRange(4000.f, 9000.f);
	const float Angle = FMath::FRandRange(0.f, 2.f * PI);
	return Base + FVector(FMath::Cos(Angle) * Jitter, FMath::Sin(Angle) * Jitter, 0.f);
}

void ASkyburnProtocolEventManager::Announce(const FText& Message)
{
	if (ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		GS->BroadcastEvent(Message);
	}
	USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Interact, GetActorLocation());
}

void ASkyburnProtocolEventManager::SpawnRaidParty()
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}
	ClearRaidParty();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector Loc = AnnouncedLocation + FVector(180.f * i, 120.f * (i - 1), 90.f);
		if (ARaiderCharacter* Raider = World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			SpawnedRaiders.Add(Raider);
		}
	}
}

void ASkyburnProtocolEventManager::ClearRaidParty()
{
	for (const TWeakObjectPtr<AActor>& Weak : SpawnedRaiders)
	{
		if (AActor* Actor = Weak.Get())
		{
			Actor->Destroy();
		}
	}
	SpawnedRaiders.Reset();
}

bool ASkyburnProtocolEventManager::StartEvent(FName EventId, bool bDebug)
{
	if (!HasAuthority() || bEventActive)
	{
		return false;
	}
	BuildDefaultDefs();
	const FSkyburnProtocolWorldEventDef* Def = FindDef(EventId);
	if (!Def)
	{
		return false;
	}

	const ESkyburnProtocolPlanet Planet = CurrentPlanet();
	const bool bHaven = Planet == ESkyburnProtocolPlanet::Haven;
	if (bHaven && !bDebug)
	{
		return false;
	}

	bEventActive = true;
	bDebugTest = bDebug;
	bLocalFight = !bHaven || bDebug;
	ActiveEventId = Def->EventId;
	TimeRemaining = Def->DurationSeconds;
	AnnouncedRadius = FMath::Clamp(Def->RadiusCm, 15000.f, 25000.f);
	AnnouncedLocation = bLocalFight ? PickLocation(*Def) : FVector::ZeroVector;

	const TCHAR* PlanetName = TEXT("Haven");
	if (Planet == ESkyburnProtocolPlanet::Homestead) PlanetName = TEXT("Homestead");
	if (Planet == ESkyburnProtocolPlanet::Ashwake) PlanetName = TEXT("Ashwake");
	if (bHaven && !bDebug)
	{
		PlanetName = Def->EventId == TEXT("heist") ? TEXT("Ashwake") : TEXT("Homestead");
	}

	FString Line = FString::Printf(TEXT("%s - %s"), *Def->DisplayName.ToString(), *Def->Detail.ToString());
	if (bHaven && !bDebug)
	{
		Line = FString::Printf(TEXT("%s - %s"), *Def->DisplayName.ToString(), PlanetName);
	}
	if (bDebug && bHaven)
	{
		Line = FString::Printf(TEXT("[TEST] %s"), *Line);
	}
	ActiveTitle = FText::FromString(Line);
	Announce(ActiveTitle);

	if (bLocalFight && Def->bSpawnRaiders)
	{
		SpawnRaidParty();
	}

	UE_LOG(LogTemp, Log, TEXT("WORLDEVENT start=%s test=%d local=%d"), *Def->EventId.ToString(), bDebug ? 1 : 0, bLocalFight ? 1 : 0);
	return true;
}

void ASkyburnProtocolEventManager::EndEvent()
{
	if (!HasAuthority() || !bEventActive)
	{
		return;
	}
	ClearRaidParty();
	bEventActive = false;
	bLocalFight = false;
	bDebugTest = false;
	TimeRemaining = 0.f;
	ActiveEventId = NAME_None;
	ActiveTitle = FText::GetEmpty();
	IntervalRemaining = StartIntervalSeconds;
	UE_LOG(LogTemp, Log, TEXT("WORLDEVENT end"));
}

void ASkyburnProtocolEventManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}

	if (bEventActive)
	{
		TimeRemaining = FMath::Max(0.f, TimeRemaining - DeltaSeconds);
		if (TimeRemaining <= 0.f)
		{
			EndEvent();
		}
		return;
	}

	const USkyburnProtocolGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<USkyburnProtocolGameInstance>() : nullptr;
	if (!GI || !GI->bAutoWorldEventsEnabled)
	{
		return; // auto world events disabled by config
	}
	IntervalRemaining -= DeltaSeconds;
	if (IntervalRemaining > 0.f || EventDefs.Num() == 0)
	{
		return;
	}

	const ESkyburnProtocolPlanet Planet = CurrentPlanet();
	const FSkyburnProtocolWorldEventDef& Def = EventDefs[NextDefIndex % EventDefs.Num()];
	NextDefIndex++;

	if (Planet == ESkyburnProtocolPlanet::Haven)
	{
		// Haven stays safe. Players still hear that a fight started elsewhere.
		bEventActive = true;
		bDebugTest = false;
		bLocalFight = false;
		ActiveEventId = Def.EventId;
		TimeRemaining = 8.f;
		AnnouncedRadius = 0.f;
		AnnouncedLocation = FVector::ZeroVector;
		const TCHAR* Where = Def.EventId == TEXT("heist") ? TEXT("Ashwake") : TEXT("Homestead");
		ActiveTitle = FText::FromString(FString::Printf(TEXT("%s - %s"), *Def.DisplayName.ToString(), Where));
		Announce(ActiveTitle);
		IntervalRemaining = StartIntervalSeconds;
		return;
	}

	StartEvent(Def.EventId, false);
}
