// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SkyburnProtocolRaiderBrainComponent.generated.h"

class ARaiderCharacter;
class APawn;

UENUM()
enum class ESkyburnProtocolRaiderStance : uint8
{
	Patrol,
	Search,
	Combat,
	Cover,
	Flank,
	Downed
};

/**
 * Gameplay-side raider brain: patrol, hear gunshots, search last known,
 * take cover, flank, crawl while downed, call reinforcements on alarm.
 * Raider pawn health and downed flags stay on ARaiderCharacter.
 */
UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API USkyburnProtocolRaiderBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkyburnProtocolRaiderBrainComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void HearGunshot(const FVector& Location);
	void NotifyAlarm(const FVector& Location);

protected:
	APawn* FindPlayer() const;
	bool HasLineOfSight(APawn* Player) const;
	bool FindCover(const FVector& Threat, FVector& OutCover) const;
	FVector FindFlank(APawn* Player) const;
	void DriveToward(const FVector& Dest, float Scale);
	void TryShoot(APawn* Player, float DeltaTime);
	void TickPatrol(float DeltaTime);
	void TickSearch(float DeltaTime);
	void TickCombat(APawn* Player, float DeltaTime);
	void TickDowned(float DeltaTime);
	void MaybeReinforce();

	ESkyburnProtocolRaiderStance Stance = ESkyburnProtocolRaiderStance::Patrol;
	FVector Home = FVector::ZeroVector;
	FVector PatrolTarget = FVector::ZeroVector;
	FVector LastKnown = FVector::ZeroVector;
	FVector CoverPoint = FVector::ZeroVector;
	float SearchRemaining = 0.f;
	float FireCooldown = 0.f;
	float StanceTime = 0.f;
	float AlarmListen = 0.f;
	bool bHeardShot = false;
	int32 PatrolIndex = 0;
};
