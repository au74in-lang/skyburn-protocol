// Copyright Skyburn Protocol. All Rights Reserved.

#include "VFX/SkyburnProtocolFXLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "Containers/Map.h"

namespace SkyburnProtocolFXPrivate
{
	static UNiagaraSystem* LoadSystem(const FString& Path)
	{
		if (Path.IsEmpty())
		{
			return nullptr;
		}
		static TMap<FString, TWeakObjectPtr<UNiagaraSystem>> Cache;
		static TSet<FString> Missing;
		if (UNiagaraSystem* Cached = Cache.FindRef(Path).Get())
		{
			return Cached;
		}
		if (Missing.Contains(Path))
		{
			return nullptr;
		}
		UNiagaraSystem* Loaded = LoadObject<UNiagaraSystem>(nullptr, *Path);
		if (Loaded)
		{
			Cache.Add(Path, Loaded);
		}
		else
		{
			Missing.Add(Path);
		}
		return Loaded;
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

FString USkyburnProtocolFXLibrary::SystemPathFor(ESkyburnProtocolFX FX)
{
	switch (FX)
	{
	case ESkyburnProtocolFX::Muzzle: return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Muzzle"));
	case ESkyburnProtocolFX::Dust: return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Dust"));
	case ESkyburnProtocolFX::Sparks: return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Sparks"));
	case ESkyburnProtocolFX::Smoke: return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Smoke"));
	case ESkyburnProtocolFX::EngineExhaust: return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_EngineExhaust"));
	default: return FString();
	}
}

FString USkyburnProtocolFXLibrary::NamedSystemPathFor(FName FXName)
{
	const FString Name = FXName.ToString();
	if (Name.Equals(TEXT("Muzzle"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Muzzle"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Muzzle"));
	}
	if (Name.Equals(TEXT("Dust"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Dust"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Dust"));
	}
	if (Name.Equals(TEXT("Sparks"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Sparks"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Sparks"));
	}
	if (Name.Equals(TEXT("Smoke"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Smoke"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Smoke"));
	}
	if (Name.Equals(TEXT("EngineExhaust"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_EngineExhaust"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_EngineExhaust"));
	}
	if (Name.Equals(TEXT("Impact"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_Impact"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_Impact"));
	}
	if (Name.Equals(TEXT("ShieldHit"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_ShieldHit"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_ShieldHit"));
	}
	if (Name.Equals(TEXT("ShieldBreak"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_ShieldBreak"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_ShieldBreak"));
	}
	if (Name.Equals(TEXT("HeatShimmer"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_HeatShimmer"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_HeatShimmer"));
	}
	if (Name.Equals(TEXT("AtmosphericEntry"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_AtmosphericEntry"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_AtmosphericEntry"));
	}
	if (Name.Equals(TEXT("VaporTrail"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_VaporTrail"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_VaporTrail"));
	}
	if (Name.Equals(TEXT("JumpStreak"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("NS_JumpStreak"), ESearchCase::IgnoreCase))
	{
		return SkyburnProtocolFXPrivate::ArtPath(TEXT("NS_JumpStreak"));
	}
	return FString();
}

void USkyburnProtocolFXLibrary::SpawnFX(UObject* WorldContext, ESkyburnProtocolFX FX, const FVector& Location, const FRotator& Rotation)
{
	if (!WorldContext)
	{
		return;
	}

	UNiagaraSystem* System = SkyburnProtocolFXPrivate::LoadSystem(SystemPathFor(FX));
	if (!System)
	{
		const TCHAR* LegacyName = nullptr;
		switch (FX)
		{
		case ESkyburnProtocolFX::Muzzle: LegacyName = TEXT("NS_Muzzle"); break;
		case ESkyburnProtocolFX::Dust: LegacyName = TEXT("NS_Dust"); break;
		case ESkyburnProtocolFX::Sparks: LegacyName = TEXT("NS_Sparks"); break;
		case ESkyburnProtocolFX::Smoke: LegacyName = TEXT("NS_Smoke"); break;
		case ESkyburnProtocolFX::EngineExhaust: LegacyName = TEXT("NS_EngineExhaust"); break;
		default: break;
		}
		if (LegacyName)
		{
			System = SkyburnProtocolFXPrivate::LoadSystem(SkyburnProtocolFXPrivate::LegacyPath(LegacyName));
		}
	}

	SkyburnProtocolFXPrivate::SpawnLoaded(WorldContext, System, Location, Rotation);
}

void USkyburnProtocolFXLibrary::SpawnNamedFX(UObject* WorldContext, FName FXName, const FVector& Location, const FRotator& Rotation)
{
	if (!WorldContext)
	{
		return;
	}

	UNiagaraSystem* System = SkyburnProtocolFXPrivate::LoadSystem(NamedSystemPathFor(FXName));
	if (!System)
	{
		const FString Legacy = FString::Printf(TEXT("/Game/FX/%s.%s"), *FXName.ToString(), *FXName.ToString());
		System = SkyburnProtocolFXPrivate::LoadSystem(Legacy);
	}

	SkyburnProtocolFXPrivate::SpawnLoaded(WorldContext, System, Location, Rotation);
}
