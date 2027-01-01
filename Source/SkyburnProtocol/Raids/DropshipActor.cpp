// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/DropshipActor.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ADropshipActor::ADropshipActor()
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
		Mesh->SetWorldScale3D(FVector(4.2f, 1.6f, 0.7f));
	}
}

void ADropshipActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADropshipActor, TargetLocation);
	DOREPLIFETIME(ADropshipActor, RaiderCount);
	DOREPLIFETIME(ADropshipActor, bUnloaded);
}

void ADropshipActor::BeginRun(const FVector& InTargetLocation, int32 InRaiderCount)
{
	TargetLocation = InTargetLocation;
	RaiderCount = FMath::Max(1, InRaiderCount);
	StartLocation = InTargetLocation + FVector(-2400.f, 0.f, 1800.f);
	SetActorLocation(StartLocation);
	FlightTime = 0.f;
	bUnloaded = false;
}

void ADropshipActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FlightTime += DeltaSeconds;
	const float Alpha = FMath::Clamp(FlightTime / 3.2f, 0.f, 1.f);
	const FVector Hover = TargetLocation + FVector(0.f, 0.f, 420.f);
	SetActorLocation(FMath::Lerp(StartLocation, Hover, Alpha));
	SetActorRotation((Hover - StartLocation).Rotation());

	if (HasAuthority() && !bUnloaded && Alpha >= 1.f)
	{
		UnloadRaiders();
	}

	if (bUnloaded && FlightTime > 6.5f)
	{
		const FVector Exit = Hover + FVector(2600.f, 400.f, 900.f);
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Exit, DeltaSeconds, 1.4f));
		if (HasAuthority() && FlightTime > 9.f)
		{
			Destroy();
		}
	}
}

void ADropshipActor::UnloadRaiders()
{
	bUnloaded = true;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 i = 0; i < RaiderCount; ++i)
	{
		const FVector Offset(FMath::FRandRange(-280.f, 280.f), FMath::FRandRange(-280.f, 280.f), 80.f);
		World->SpawnActor<ARaiderCharacter>(ARaiderCharacter::StaticClass(), TargetLocation + Offset, FRotator::ZeroRotator, Params);
	}
}
