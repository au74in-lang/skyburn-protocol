// Copyright Skyburn Protocol. All Rights Reserved.
#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace HavenBlackjackDev
{
inline bool Enabled(const UWorld* World)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
 return false;
#else
 static TAutoConsoleVariable<int32> CVar(
  TEXT("sp.BJ.TestDeck"), -1,
  TEXT("Development blackjack test hands and 1,000,000 test chips. -1: on in Play In Editor; 0: off; 1: on. Always off in release."),
  ECVF_Default);
 if (!World) return false;
 const int32 Value=CVar.GetValueOnGameThread();
 return Value < 0 ? World->WorldType == EWorldType::PIE : Value != 0;
#endif
}
}
