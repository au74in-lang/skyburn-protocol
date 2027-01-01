// Copyright Driftwake. All Rights Reserved.

#include "VFX/DriftwakeLookSubsystem.h"
#include "VFX/DriftwakeLookLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool UDriftwakeLookSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		return World->IsGameWorld();
	}
	return false;
}

void UDriftwakeLookSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UDriftwakeLookLibrary::ApplyQualityPreset(UDriftwakeLookLibrary::DetectQualityPreset());
	RefreshLook();

	InWorld.GetTimerManager().SetTimer(RefreshHandle, this, &UDriftwakeLookSubsystem::HandleRefresh, 0.35f, true);
}

void UDriftwakeLookSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshHandle);
	}
	Super::Deinitialize();
}

void UDriftwakeLookSubsystem::HandleRefresh()
{
	RefreshLook();
}

void UDriftwakeLookSubsystem::RefreshLook()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const EDriftwakePlanet Planet = UDriftwakeLookLibrary::PlanetFromWorld(World);
	if (bAppliedOnce && Planet == AppliedPlanet)
	{
		return;
	}

	UDriftwakeLookLibrary::ApplyPlanetLook(World, Planet);
	AppliedPlanet = Planet;
	bAppliedOnce = true;
}
