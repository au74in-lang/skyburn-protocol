// Copyright Driftwake. All Rights Reserved.

#include "VFX/DriftwakeFXLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"

FString UDriftwakeFXLibrary::SystemPathFor(EDriftwakeFX FX)
{
	switch (FX)
	{
	case EDriftwakeFX::Muzzle: return TEXT("/Game/FX/NS_Muzzle.NS_Muzzle");
	case EDriftwakeFX::Dust: return TEXT("/Game/FX/NS_Dust.NS_Dust");
	case EDriftwakeFX::Sparks: return TEXT("/Game/FX/NS_Sparks.NS_Sparks");
	case EDriftwakeFX::Smoke: return TEXT("/Game/FX/NS_Smoke.NS_Smoke");
	case EDriftwakeFX::EngineExhaust: return TEXT("/Game/FX/NS_EngineExhaust.NS_EngineExhaust");
	default: return FString();
	}
}

void UDriftwakeFXLibrary::SpawnFX(UObject* WorldContext, EDriftwakeFX FX, const FVector& Location, const FRotator& Rotation)
{
	if (!WorldContext)
	{
		return;
	}

	const FString Path = SystemPathFor(FX);
	if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *Path))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, System, Location, Rotation, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
	}
}
