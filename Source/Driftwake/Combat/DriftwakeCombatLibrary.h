// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeCombatLibrary.generated.h"

class UAbilitySystemComponent;
class AActor;

UCLASS()
class DRIFTWAKE_API UDriftwakeCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Driftwake|Combat")
	static EDriftwakeHitZone HitZoneFromBone(FName BoneName);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Combat")
	static EDriftwakeHitZone HitZoneFromHit(const FHitResult& Hit);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Combat")
	static float ApplyZonedDamage(AActor* Target, float BaseDamage, EDriftwakeHitZone Zone, AActor* InstigatorActor);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Combat")
	static bool TargetHasHelmet(AActor* Target);

	static UAbilitySystemComponent* GetASC(AActor* Actor);
};
