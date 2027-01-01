// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolCombatLibrary.generated.h"

class UAbilitySystemComponent;
class AActor;

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Combat")
	static ESkyburnProtocolHitZone HitZoneFromBone(FName BoneName);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Combat")
	static ESkyburnProtocolHitZone HitZoneFromHit(const FHitResult& Hit);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Combat")
	static float ApplyZonedDamage(AActor* Target, float BaseDamage, ESkyburnProtocolHitZone Zone, AActor* InstigatorActor);

	/** Same as ApplyZonedDamage, but Haven safe-zone rules do not block it. Used by SkyburnDamage. */
	static float ApplyZonedDamageForced(AActor* Target, float BaseDamage, ESkyburnProtocolHitZone Zone, AActor* InstigatorActor);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Combat")
	static bool TargetHasHelmet(AActor* Target);

	static UAbilitySystemComponent* GetASC(AActor* Actor);
};
