// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HomeRaidSubsystem.generated.h"

class AHomeRaidStateActor;
class APlayerController;

/**
 * Homestead raid and defense rules.
 * Gameplay owns combat feel. Loot/Economy owns plots, walls, locks, and turrets.
 * This subsystem owns raid start, banners, lockout warnings, and reinforcement counts.
 */
UCLASS()
class SKYBURNPROTOCOL_API UHomeRaidSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void EnsureStateActor();

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	void StartHomeRaid();

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	void EndHomeRaid(bool bDefendersWon);

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	bool IsHomeUnderAttack() const;

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	void SetDefenseLevel(int32 DefenseLevel);

	/** Walls max 3, locks max 3, turrets max 2. Turret damage is 8 + defense research * 3.5. */
	UFUNCTION(BlueprintCallable, Category = "Homestead")
	int32 GetRaiderCountForDefense() const;

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	float GetTurretDamage(int32 DefenseResearchRank) const;

protected:
	AHomeRaidStateActor* FindStateActor() const;

	UPROPERTY()
	TWeakObjectPtr<AHomeRaidStateActor> StateActor;

	int32 CachedDefenseLevel = 0;
};
