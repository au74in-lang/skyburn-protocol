// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/ExtractionPoint.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/StarMapSubsystem.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Engine/GameInstance.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AExtractionPoint::AExtractionPoint()
{
	bReplicates = true;
	SetReplicateMovement(false);

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->InitBoxExtent(FVector(280.f, 280.f, 160.f));
	Bounds->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Bounds);

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Bounds);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		Marker->SetStaticMesh(CylinderMesh.Object);
		Marker->SetRelativeScale3D(FVector(4.5f, 4.5f, 0.12f));
	}
}

void AExtractionPoint::BeginPlay()
{
	Super::BeginPlay();
	if (Bounds)
	{
		Bounds->OnComponentBeginOverlap.AddDynamic(this, &AExtractionPoint::OnOverlap);
	}
}

void AExtractionPoint::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	(void)OverlappedComponent;
	(void)OtherComp;
	(void)OtherBodyIndex;
	(void)bFromSweep;
	(void)SweepResult;
	TryExtract(OtherActor);
}

void AExtractionPoint::TryExtract(AActor* OtherActor)
{
	if (!HasAuthority() || !OtherActor)
	{
		return;
	}

	APlayerController* PC = nullptr;
	if (ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(OtherActor))
	{
		if (Character->IsDead())
		{
			return;
		}
		PC = Cast<APlayerController>(Character->GetController());
	}
	else if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(OtherActor))
	{
		PC = Cast<APlayerController>(Ship->GetController());
	}

	if (!PC)
	{
		return;
	}

	if (URaidInstanceSubsystem* Raid = GetWorld()->GetSubsystem<URaidInstanceSubsystem>())
	{
		Raid->CompleteExtraction(PC);
	}

	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UStarMapSubsystem* StarMap = GI->GetSubsystem<UStarMapSubsystem>())
		{
			StarMap->BeginAtmosphereExit(PC);
		}
	}
}
