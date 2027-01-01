// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeStarMapActor.generated.h"

class UStaticMeshComponent;
class UCameraComponent;
class USceneComponent;
class APlayerController;
class UDriftwakeStarMapOverlayWidget;

/**
 * Destiny-style 3D star map. Planets rotate. Hover only names a world.
 * Click selects and zooms. The zoomed globe shows availability only.
 */
UCLASS()
class DRIFTWAKE_API ADriftwakeStarMapActor : public AActor
{
	GENERATED_BODY()

public:
	ADriftwakeStarMapActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void OpenFor(APlayerController* Controller);

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void CloseMap();

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void ClearSelection();

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	void ConfirmTravel();

	UFUNCTION(BlueprintCallable, Category = "StarMap")
	bool IsOpen() const { return bOpen; }

protected:
	void BuildPlanets();
	void UpdateHoverAndClick();
	void SelectPlanet(EDriftwakePlanet Planet);
	void UpdateCamera(float DeltaSeconds);
	EDriftwakePlanet PlanetFromComponent(const UPrimitiveComponent* Component) const;
	FText AvailabilityFor(EDriftwakePlanet Planet) const;
	FText NameFor(EDriftwakePlanet Planet) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> MapCamera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HavenPlanet;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HomesteadPlanet;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> AshwakePlanet;

	UPROPERTY() TWeakObjectPtr<APlayerController> ViewingController;
	UPROPERTY() TObjectPtr<UDriftwakeStarMapOverlayWidget> Overlay;

	FVector OverviewLocation = FVector(-1800.f, 0.f, 420.f);
	FRotator OverviewRotation = FRotator(-8.f, 0.f, 0.f);
	FVector CameraTargetLocation = FVector(-1800.f, 0.f, 420.f);
	FRotator CameraTargetRotation = FRotator(-8.f, 0.f, 0.f);

	bool bOpen = false;
	bool bZoomed = false;
	EDriftwakePlanet SelectedPlanet = EDriftwakePlanet::Haven;
	EDriftwakePlanet HoveredPlanet = EDriftwakePlanet::Haven;
	bool bHasHover = false;
};
