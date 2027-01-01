// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/SupplyDropActor.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Loot/Inventory/LootContainer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ASupplyDropActor::ASupplyDropActor()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetWorldScale3D(FVector(0.9f, 0.9f, 0.9f));
	}
}

void ASupplyDropActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASupplyDropActor, LandLocation);
	DOREPLIFETIME(ASupplyDropActor, bRichDrop);
	DOREPLIFETIME(ASupplyDropActor, bLanded);
}

void ASupplyDropActor::BeginDrop(const FVector& InLandLocation, bool bRich)
{
	LandLocation = InLandLocation;
	bRichDrop = bRich;
	bLanded = false;
	SetActorLocation(LandLocation + FVector(0.f, 0.f, 2200.f));
}

void ASupplyDropActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bLanded)
	{
		return;
	}

	const FVector Next = FMath::VInterpConstantTo(GetActorLocation(), LandLocation, DeltaSeconds, 700.f);
	SetActorLocation(Next);
	if (FVector::Dist(Next, LandLocation) <= 12.f)
	{
		Land();
	}
}

void ASupplyDropActor::Land()
{
	bLanded = true;
	SetActorLocation(LandLocation);

	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ALootContainer* Crate = World->SpawnActor<ALootContainer>(ALootContainer::StaticClass(), LandLocation, FRotator::ZeroRotator, Params))
	{
		if (URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>())
		{
			Crate->SetContents(Raid->RollCrateContents(bRichDrop, 3));
		}
	}

	Destroy();
}
