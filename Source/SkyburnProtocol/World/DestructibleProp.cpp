// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/DestructibleProp.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "VFX/SkyburnProtocolFXLibrary.h"
#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"

ADestructibleProp::ADestructibleProp()
{
	bReplicates = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}

	FractureComponent = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("Fracture"));
	FractureComponent->SetupAttachment(Mesh);
	FractureComponent->SetVisibility(false);
}

void ADestructibleProp::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	if (bBroken)
	{
		ApplyBrokenVisuals();
	}
}

void ADestructibleProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADestructibleProp, Health);
	DOREPLIFETIME(ADestructibleProp, bBroken);
}

void ADestructibleProp::OnRep_Broken()
{
	if (bBroken)
	{
		ApplyBrokenVisuals();
	}
}

float ADestructibleProp::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority() || bBroken)
	{
		return Applied;
	}

	Health -= DamageAmount;
	if (Health <= 0.f)
	{
		BreakApart();
	}
	return Applied;
}

void ADestructibleProp::ApplyBrokenVisuals()
{
	if (Mesh)
	{
		Mesh->SetVisibility(false, false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	USkyburnProtocolFXLibrary::SpawnFX(this, Kind == ESkyburnProtocolDestructibleKind::Glass ? ESkyburnProtocolFX::Sparks : ESkyburnProtocolFX::Dust, GetActorLocation(), GetActorRotation());
	USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Hit, GetActorLocation());

	if (FractureAsset && FractureComponent)
	{
		FractureComponent->SetRestCollection(FractureAsset, true);
		FractureComponent->SetVisibility(true);
		FractureComponent->SetSimulatePhysics(true);
	}
}

void ADestructibleProp::BreakApart()
{
	bBroken = true;
	ApplyBrokenVisuals();

	if (FractureAsset)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Offset(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), 20.f);
		if (AStaticMeshActor* Debris = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), GetActorLocation() + Offset, FRotator::ZeroRotator))
		{
			if (UStaticMeshComponent* DebrisMesh = Debris->GetStaticMeshComponent())
			{
				DebrisMesh->SetMobility(EComponentMobility::Movable);
				DebrisMesh->SetStaticMesh(Mesh->GetStaticMesh());
				DebrisMesh->SetWorldScale3D(FVector(0.2f));
				DebrisMesh->SetSimulatePhysics(true);
			}
			Debris->SetLifeSpan(6.f);
		}
	}

	SetLifeSpan(0.2f);
}
