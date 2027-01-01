// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExtractionPoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Ground extract volume. Leaving alive in a ship still extracts; this pad still works. */
UCLASS()
class SKYBURNPROTOCOL_API AExtractionPoint : public AActor
{
	GENERATED_BODY()

public:
	AExtractionPoint();

	virtual void BeginPlay() override;

protected:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryExtract(AActor* OtherActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extract")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Extract")
	TObjectPtr<UStaticMeshComponent> Marker;
};
