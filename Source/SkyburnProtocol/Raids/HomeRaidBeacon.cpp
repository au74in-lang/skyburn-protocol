// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/HomeRaidBeacon.h"
#include "Raids/HomeRaidSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AHomeRaidBeacon::AHomeRaidBeacon()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetWorldScale3D(FVector(0.7f, 0.7f, 1.4f));
	}
}

void AHomeRaidBeacon::Interact(APawn* InstigatorPawn)
{
	(void)InstigatorPawn;
	if (!HasAuthority())
	{
		return;
	}

	if (UHomeRaidSubsystem* Homes = GetWorld() ? GetWorld()->GetSubsystem<UHomeRaidSubsystem>() : nullptr)
	{
		if (Homes->IsHomeUnderAttack())
		{
			Homes->EndHomeRaid(true);
		}
		else
		{
			Homes->StartHomeRaid();
		}
	}
}

FText AHomeRaidBeacon::GetInteractPrompt() const
{
	if (const UHomeRaidSubsystem* Homes = GetWorld() ? GetWorld()->GetSubsystem<UHomeRaidSubsystem>() : nullptr)
	{
		if (Homes->IsHomeUnderAttack())
		{
			return FText::FromString(TEXT("Drive off raid"));
		}
	}
	return FText::FromString(TEXT("Start home raid"));
}
