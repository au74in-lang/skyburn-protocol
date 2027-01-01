// Copyright Driftwake. All Rights Reserved.

#include "Raids/VaultTerminal.h"
#include "Loot/Inventory/LootContainer.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Core/DriftwakeTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Framework/DriftwakeGameState.h"
#include "Kismet/GameplayStatics.h"

AVaultTerminal::AVaultTerminal()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetWorldScale3D(FVector(0.5f, 0.3f, 1.1f));
	}

	HackSeconds = DriftwakeConstants::VaultHackSeconds;
	AlarmCountdownSeconds = DriftwakeConstants::VaultAlarmCountdownSeconds;
}

void AVaultTerminal::BeginPlay()
{
	Super::BeginPlay();
}

void AVaultTerminal::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVaultTerminal, HackProgress);
	DOREPLIFETIME(AVaultTerminal, bHacking);
	DOREPLIFETIME(AVaultTerminal, bAlarmActive);
	DOREPLIFETIME(AVaultTerminal, bLootReleased);
	DOREPLIFETIME(AVaultTerminal, CountdownRemaining);
}

void AVaultTerminal::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn || bLootReleased)
	{
		return;
	}

	CurrentHacker = InstigatorPawn;
	bHacking = true;
}

FText AVaultTerminal::GetInteractPrompt() const
{
	if (bLootReleased)
	{
		return FText::FromString(TEXT("Vault open"));
	}
	if (bAlarmActive)
	{
		return FText::FromString(TEXT("Alarm"));
	}
	return FText::FromString(TEXT("Hack vault"));
}

void AVaultTerminal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	if (bHacking && !bAlarmActive && !bLootReleased)
	{
		APawn* Hacker = CurrentHacker.Get();
		if (!Hacker || FVector::Dist(Hacker->GetActorLocation(), GetActorLocation()) > 280.f)
		{
			bHacking = false;
			HackProgress = 0.f;
			return;
		}

		HackProgress = FMath::Clamp(HackProgress + (DeltaSeconds / FMath::Max(0.1f, HackSeconds)), 0.f, 1.f);
		if (HackProgress >= 1.f)
		{
			CompleteHack();
		}
	}

	if (bAlarmActive && !bLootReleased)
	{
		CountdownRemaining = FMath::Max(0.f, CountdownRemaining - DeltaSeconds);
		if (CountdownRemaining <= 0.f)
		{
			FinishCountdown();
		}
	}
}

void AVaultTerminal::CompleteHack()
{
	bHacking = false;
	bAlarmActive = true;
	CountdownRemaining = AlarmCountdownSeconds;

	if (ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr)
	{
		GS->BroadcastEvent(FText::FromString(TEXT("VAULT ALARM")));
	}

	SpawnReinforcements();
}

void AVaultTerminal::SpawnReinforcements()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (int32 i = 0; i < ReinforcementCount; ++i)
	{
		const FVector Offset(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 80.f);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), GetActorLocation() + Offset, FRotator::ZeroRotator, Params);
	}
}

void AVaultTerminal::FinishCountdown()
{
	bAlarmActive = false;
	bLootReleased = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ALootContainer* Loot = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), GetActorLocation() + FVector(80.f, 0.f, 40.f), FRotator::ZeroRotator, Params))
	{
		TArray<FDriftwakeItemStack> Contents;
		FDriftwakeItemStack Core;
		Core.ItemId = TEXT("wake_core");
		Core.Quantity = 1;
		Core.RaidRarity = EDriftwakeRaidRarity::Epic;
		Contents.Add(Core);
		Loot->SetContents(Contents);
	}

	if (ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("VAULT OPEN")));
	}
}
