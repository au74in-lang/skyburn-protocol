// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
struct FHitResult;

// Generated from SourceArt/Ships/C2Retractable/c2_gear_rig.json.
// Meshes already include the 0.88 scale.
namespace SkyburnC2Gear
{
	bool IsGearMesh(const UStaticMesh* Mesh);
	UStaticMesh* LoadHull();
	void Setup(AActor* Owner, UStaticMeshComponent* Hull);
	void Clear(AActor* Owner);
	void Apply(AActor* Owner, float Alpha);
	bool TraceGround(AActor* Owner, UStaticMeshComponent* Hull, float MaxDistance, FHitResult& Hit);
}
