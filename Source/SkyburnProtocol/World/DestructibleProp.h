// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Actor.h"
#include "DestructibleProp.generated.h"

class UStaticMeshComponent;
class UGeometryCollectionComponent;
class UGeometryCollection;

UENUM(BlueprintType)
enum class ESkyburnProtocolDestructibleKind : uint8
{
	Crate,
	Glass,
	Cover
};

/**
 * Selected props can break. If a Chaos Geometry Collection is assigned, it fractures.
 * Otherwise the mesh hides and simple debris is spawned so the raid loop still works.
 */
UCLASS()
class SKYBURNPROTOCOL_API ADestructibleProp : public AActor
{
	GENERATED_BODY()

public:
	ADestructibleProp();

	virtual void BeginPlay() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	ESkyburnProtocolDestructibleKind Kind = ESkyburnProtocolDestructibleKind::Crate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	float MaxHealth = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destruction")
	TObjectPtr<UGeometryCollection> FractureAsset;

protected:
	void BreakApart();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UGeometryCollectionComponent> FractureComponent;

	UPROPERTY(Replicated)
	float Health = 40.f;

	UPROPERTY(ReplicatedUsing = OnRep_Broken)
	bool bBroken = false;

	UFUNCTION()
	void OnRep_Broken();

	void ApplyBrokenVisuals();
};
