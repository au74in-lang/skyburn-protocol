// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/SearchlightRoute.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ASearchlightRoute::ASearchlightRoute()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
	Spline->SetClosedLoop(true);
}

void ASearchlightRoute::SetRoutePoints(const TArray<FVector>& WorldPoints)
{
	if (!Spline)
	{
		return;
	}

	Spline->ClearSplinePoints(false);
	for (const FVector& Point : WorldPoints)
	{
		Spline->AddSplinePoint(Point, ESplineCoordinateSpace::World, false);
	}
	Spline->SetClosedLoop(true, false);
	Spline->UpdateSpline();

#if WITH_EDITOR
	if (!RouteId.IsNone())
	{
		SetActorLabel(RouteId.ToString());
	}
#endif
}

FVector ASearchlightRoute::GetLocationAlongRoute(float Alpha) const
{
	if (!Spline || Spline->GetNumberOfSplinePoints() == 0)
	{
		return GetActorLocation();
	}

	const float Length = Spline->GetSplineLength();
	const float Distance = FMath::Fmod(FMath::Max(0.f, Alpha), 1.f) * Length;
	return Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

void ASearchlightRoute::FindAll(const UObject* WorldContext, TArray<ASearchlightRoute*>& OutRoutes)
{
	OutRoutes.Reset();
	if (!WorldContext)
	{
		return;
	}

	UWorld* World = WorldContext->GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ASearchlightRoute> It(World); It; ++It)
	{
		if (ASearchlightRoute* Route = *It)
		{
			OutRoutes.Add(Route);
		}
	}
}
