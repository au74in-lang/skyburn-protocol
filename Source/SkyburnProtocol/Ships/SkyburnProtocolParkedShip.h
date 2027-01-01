// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyburnProtocolParkedShip.generated.h"

class UStaticMeshComponent;

/** Parked Loan Skiff assembled from the imported hull, canopy, engines, and gear. */
UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolParkedShip : public AActor
{
	GENERATED_BODY()

public:
	ASkyburnProtocolParkedShip();
	virtual void BeginPlay() override;

	static UStaticMesh* LoadShipPart(const TCHAR* Token);

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Hull;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Canopy;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EngineL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> EngineR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Gear;
};
