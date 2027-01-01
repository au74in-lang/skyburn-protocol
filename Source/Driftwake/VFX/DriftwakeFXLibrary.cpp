// Copyright Driftwake. All Rights Reserved.

#include "VFX/DriftwakeFXLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"

namespace DriftwakeFXPrivate
{
	static UNiagaraSystem* LoadSystem(const FString& Path)
	{
		if (Path.IsEmpty())
		{
			return nullptr;
		}
		return LoadObject<UNiagaraSystem>(nullptr, *Path);
	}

	static void SpawnLoaded(UObject* WorldContext, UNiagaraSystem* System, const FVector& Location, const FRotator& Rotation)
	{
		if (!WorldContext || !System)
		{
			return;
		}
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, System, Location, Rotation, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
	}

	static FString ArtPath(const TCHAR* AssetName)
	{
		return FString::Printf(TEXT("/Game/VFX/%s.%s"), AssetName, AssetName);
	}

	static FString LegacyPath(const TCHAR* AssetName)
	{
		return FString::Printf(TEXT("/Game/FX/%s.%s"), AssetName, AssetName);
	}
}

FString UDriftwakeFXLibrary::SystemPathFor(EDriftwakeFX FX)
{
	switch (FX)
	{
	case EDriftwakeFX::Muzzle: return DriftwakeFXPrivate::ArtPath(TEXT("NS_Muzzle"));
	case EDriftwakeFX::Dust: return DriftwakeFXPrivate::ArtPath(TEXT("NS_Dust"));
	case EDriftwakeFX::Sparks: return DriftwakeFXPrivate::ArtPath(TEXT("NS_Sparks"));
	case EDriftwakeFX::Smoke: return DriftwakeFXPrivate::ArtPath(TEXT("NS_Smoke"));
	case EDriftwakeFX::EngineExhaust: return DriftwakeFXPrivate::ArtPath(TEXT("NS_EngineExhaust"));
	default: return FString();
	}
}

FString UDriftwakeFXLibrary::NamedSystemPathFor(FName FXName)
{
	const FString Name = FXName.ToString();
	if (Name.Equals(TEXT("Muzzle"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Muzzle"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_Muzzle"));
	}
	if (Name.Equals(TEXT("Dust"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Dust"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_Dust"));
	}
	if (Name.Equals(TEXT("Sparks"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Sparks"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_Sparks"));
	}
	if (Name.Equals(TEXT("Smoke"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Smoke"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_Smoke"));
	}
	if (Name.Equals(TEXT("EngineExhaust"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_EngineExhaust"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_EngineExhaust"));
	}
	if (Name.Equals(TEXT("Impact"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Impact"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_Impact"));
	}
	if (Name.Equals(TEXT("ShieldHit"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_ShieldHit"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_ShieldHit"));
	}
	if (Name.Equals(TEXT("ShieldBreak"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_ShieldBreak"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_ShieldBreak"));
	}
	if (Name.Equals(TEXT("HeatShimmer"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_HeatShimmer"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_HeatShimmer"));
	}
	if (Name.Equals(TEXT("AtmosphericEntry"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_AtmosphericEntry"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_AtmosphericEntry"));
	}
	if (Name.Equals(TEXT("VaporTrail"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_VaporTrail"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_VaporTrail"));
	}
	if (Name.Equals(TEXT("JumpStreak"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_JumpStreak"), ESearchCase::IgnoreCase))
	{
		return DriftwakeFXPrivate::ArtPath(TEXT("NS_JumpStreak"));
	}
	return FString();
}

void UDriftwakeFXLibrary::SpawnFX(UObject* WorldContext, EDriftwakeFX FX, const FVector& Location, const FRotator& Rotation)
{
	if (!WorldContext)
	{
		return;
	}

	UNiagaraSystem* System = DriftwakeFXPrivate::LoadSystem(SystemPathFor(FX));
	if (!System)
	{
		const TCHAR* LegacyName = nullptr;
		switch (FX)
		{
		case EDriftwakeFX::Muzzle: LegacyName = TEXT("NS_Muzzle"); break;
		case EDriftwakeFX::Dust: LegacyName = TEXT("NS_Dust"); break;
		case EDriftwakeFX::Sparks: LegacyName = TEXT("NS_Sparks"); break;
		case EDriftwakeFX::Smoke: LegacyName = TEXT("NS_Smoke"); break;
		case EDriftwakeFX::EngineExhaust: LegacyName = TEXT("NS_EngineExhaust"); break;
		default: break;
		}
		if (LegacyName)
		{
			System = DriftwakeFXPrivate::LoadSystem(DriftwakeFXPrivate::LegacyPath(LegacyName));
		}
	}

	DriftwakeFXPrivate::SpawnLoaded(WorldContext, System, Location, Rotation);
}

void UDriftwakeFXLibrary::SpawnNamedFX(UObject* WorldContext, FName FXName, const FVector& Location, const FRotator& Rotation)
{
	if (!WorldContext)
	{
		return;
	}

	UNiagaraSystem* System = DriftwakeFXPrivate::LoadSystem(NamedSystemPathFor(FXName));
	if (!System)
	{
		const FString Legacy = FString::Printf(TEXT("/Game/FX/%s.%s"), *FXName.ToString(), *FXName.ToString());
		System = DriftwakeFXPrivate::LoadSystem(Legacy);
	}

	DriftwakeFXPrivate::SpawnLoaded(WorldContext, System, Location, Rotation);
}
