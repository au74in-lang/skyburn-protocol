// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyburnProtocolHavenOutskirts.generated.h"

class UHierarchicalInstancedStaticMeshComponent;

/** Runtime Haven outskirts: hills, rocks, and hub structures outside the spawn view. */
UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolHavenOutskirts : public AActor
{
	GENERATED_BODY()

public:
	ASkyburnProtocolHavenOutskirts();
	virtual void BeginPlay() override;

	static void EnsureInWorld(UWorld* World);

protected:
	void Build();
	UHierarchicalInstancedStaticMeshComponent* MakeInstances(const TCHAR* Name, const FLinearColor& Color, bool bCollision, float CullDistance);

	UPROPERTY()
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Hills;

	UPROPERTY()
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Rocks;

	UPROPERTY()
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Containers;

	UPROPERTY()
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Lights;

	bool bBuilt = false;
};
