// Copyright Skyburn Protocol. All Rights Reserved.

#include "VFX/SkyburnProtocolLookSubsystem.h"
#include "VFX/SkyburnProtocolLookLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool USkyburnProtocolLookSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		return World->IsGameWorld();
	}
	return false;
}

void USkyburnProtocolLookSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	USkyburnProtocolLookLibrary::ApplyQualityPreset(USkyburnProtocolLookLibrary::DetectQualityPreset());
	RefreshLook();

	InWorld.GetTimerManager().SetTimer(RefreshHandle, this, &USkyburnProtocolLookSubsystem::HandleRefresh, 0.35f, true);
}

void USkyburnProtocolLookSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshHandle);
	}
	Super::Deinitialize();
}

void USkyburnProtocolLookSubsystem::HandleRefresh()
{
	RefreshLook();
}

void USkyburnProtocolLookSubsystem::RefreshLook()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const ESkyburnProtocolPlanet Planet = USkyburnProtocolLookLibrary::PlanetFromWorld(World);
	if (bAppliedOnce && Planet == AppliedPlanet)
	{
		return;
	}

	USkyburnProtocolLookLibrary::ApplyPlanetLook(World, Planet);
	AppliedPlanet = Planet;
	bAppliedOnce = true;
}
