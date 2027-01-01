// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HavenWorldSubsystem.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API UHavenWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	static bool IsHavenWorld(const UWorld* World);

protected:
	void EnsureSpawner();
	void EnsureLocalPlayerBits();
	bool bSpawned = false;
};
