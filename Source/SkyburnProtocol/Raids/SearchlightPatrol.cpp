// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/SearchlightPatrol.h"
#include "World/SearchlightRoute.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ASearchlightPatrol::ASearchlightPatrol()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
		Mesh->SetWorldScale3D(FVector(0.4f));
	}

	SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
	SpotLight->SetupAttachment(Mesh);
	SpotLight->SetRelativeRotation(FRotator(-70.f, 0.f, 0.f));
	SpotLight->Intensity = 80000.f;
	SpotLight->OuterConeAngle = 18.f;
	SpotLight->AttenuationRadius = 4000.f;
	SpotLight->SetLightColor(FLinearColor(1.f, 0.92f, 0.75f));
	SpotLight->ContactShadowLength = 0.08f;
	SpotLight->CastShadows = true;
}

void ASearchlightPatrol::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASearchlightPatrol, PatrolAngle);
	DOREPLIFETIME(ASearchlightPatrol, Route);
	DOREPLIFETIME(ASearchlightPatrol, RouteAlpha);
}

void ASearchlightPatrol::BindRoute(ASearchlightRoute* InRoute)
{
	Route = InRoute;
	RouteAlpha = 0.f;
	if (Route)
	{
		SetActorLocation(Route->GetLocationAlongRoute(0.f));
	}
}

void ASearchlightPatrol::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Origin.IsNearlyZero())
	{
		Origin = GetActorLocation();
	}

	if (HasAuthority())
	{
		PatrolAngle += PatrolSpeed * DeltaSeconds;
		if (Route)
		{
			RouteAlpha = FMath::Fmod(RouteAlpha + PatrolSpeed * DeltaSeconds * 0.12f, 1.f);
		}
	}

	if (Route)
	{
		const FVector Here = Route->GetLocationAlongRoute(RouteAlpha);
		const FVector Next = Route->GetLocationAlongRoute(FMath::Fmod(RouteAlpha + 0.01f, 1.f));
		SetActorLocation(Here);
		const FVector Dir = (Next - Here).GetSafeNormal();
		if (!Dir.IsNearlyZero())
		{
			SpotLight->SetWorldRotation(FRotator(-75.f, Dir.Rotation().Yaw, 0.f));
		}
	}
	else
	{
		const FVector Offset(FMath::Cos(PatrolAngle) * PatrolRadius, FMath::Sin(PatrolAngle) * PatrolRadius, 0.f);
		SetActorLocation(Origin + Offset);
		SpotLight->SetWorldRotation(FRotator(-75.f, FMath::RadiansToDegrees(PatrolAngle) + 90.f, 0.f));
	}

	if (CatchBannerCooldown > 0.f)
	{
		CatchBannerCooldown -= DeltaSeconds;
	}

	if (HasAuthority())
	{
		CheckCaughtPlayer();
	}
}

void ASearchlightPatrol::CheckCaughtPlayer()
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player)
	{
		return;
	}

	const FVector ToPlayer = Player->GetActorLocation() - SpotLight->GetComponentLocation();
	const float Dist = ToPlayer.Size();
	if (Dist > SpotLight->AttenuationRadius)
	{
		return;
	}

	const FVector LightDir = SpotLight->GetForwardVector();
	const float Dot = FVector::DotProduct(LightDir, ToPlayer.GetSafeNormal());
	const float ConeCos = FMath::Cos(FMath::DegreesToRadians(SpotLight->OuterConeAngle));
	if (Dot >= ConeCos && CatchBannerCooldown <= 0.f)
	{
		CatchBannerCooldown = 6.f;
		if (ASkyburnProtocolGameState* GS = GetWorld()->GetGameState<ASkyburnProtocolGameState>())
		{
			GS->BroadcastEvent(FText::FromString(TEXT("Searchlight contact")));
		}
	}
}
