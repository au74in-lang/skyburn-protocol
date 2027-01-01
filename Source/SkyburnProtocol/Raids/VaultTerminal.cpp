// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/VaultTerminal.h"
#include "Raids/DropshipActor.h"
#include "Loot/Inventory/LootContainer.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Framework/SkyburnProtocolGameState.h"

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

	HackSeconds = SkyburnProtocolConstants::VaultHackSeconds;
	AlarmCountdownSeconds = SkyburnProtocolConstants::VaultAlarmCountdownSeconds;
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
	DOREPLIFETIME(AVaultTerminal, bReinforcementsSent);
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
	BeginAlarm();
}

void AVaultTerminal::CancelHack(APawn* InstigatorPawn)
{
	if (!HasAuthority() || bLootReleased)
	{
		return;
	}
	if (InstigatorPawn && CurrentHacker.Get() && CurrentHacker.Get() != InstigatorPawn)
	{
		return;
	}
	bHacking = false;
	HackProgress = 0.f;
	CurrentHacker.Reset();
}

FText AVaultTerminal::GetInteractPrompt() const
{
	if (bLootReleased)
	{
		return FText::FromString(TEXT("Vault open"));
	}
	if (bHacking)
	{
		return FText::FromString(TEXT("Cracking vault"));
	}
	if (bAlarmActive)
	{
		return FText::FromString(TEXT("Alarm"));
	}
	return FText::FromString(TEXT("Hold to crack vault"));
}

void AVaultTerminal::BeginAlarm()
{
	if (bAlarmActive || bReinforcementsSent)
	{
		return;
	}

	bAlarmActive = true;
	CountdownRemaining = AlarmCountdownSeconds;

	if (ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Vault alarm triggered")));
	}
}

void AVaultTerminal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	if (bHacking && !bLootReleased)
	{
		APawn* Hacker = CurrentHacker.Get();
		if (!Hacker || FVector::Dist(Hacker->GetActorLocation(), GetActorLocation()) > 280.f)
		{
			bHacking = false;
			HackProgress = 0.f;
		}
		else
		{
			HackProgress = FMath::Clamp(HackProgress + (DeltaSeconds / FMath::Max(0.1f, HackSeconds)), 0.f, 1.f);
			if (HackProgress >= 1.f)
			{
				CompleteHack();
			}
		}
	}

	if (bAlarmActive)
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
		TArray<FSkyburnProtocolItemStack> Contents;
		FSkyburnProtocolItemStack Core;
		Core.ItemId = TEXT("coil");
		Core.Quantity = 1;
		Core.RaidRarity = ESkyburnProtocolRaidRarity::Epic;
		Contents.Add(Core);
		Loot->SetContents(Contents);
	}

	if (ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Vault open")));
	}
}

void AVaultTerminal::SpawnDropship()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADropshipActor* Dropship = World->SpawnActor<ADropshipActor>(ADropshipActor::StaticClass(), GetActorLocation() + FVector(0.f, 0.f, 1800.f), FRotator::ZeroRotator, Params))
	{
		Dropship->BeginRun(GetActorLocation(), ReinforcementCount);
	}

	if (ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Dropship inbound")));
	}
}

void AVaultTerminal::FinishCountdown()
{
	bAlarmActive = false;
	if (!bReinforcementsSent)
	{
		bReinforcementsSent = true;
		SpawnDropship();
	}
}
