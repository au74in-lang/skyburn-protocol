// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolStarMapActor.generated.h"

class UStaticMeshComponent;
class UCameraComponent;
class USceneComponent;
class APlayerController;
class USkyburnProtocolStarMapOverlayWidget;

/**
 * Destiny-style 3D star map. Planets rotate. Hover only names a world.
 * Click selects and zooms. The zoomed globe shows availability only.
 */
UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolStarMapActor : public AActor
{
	GENERATED_BODY()

public:
	ASkyburnProtocolStarMapActor();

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
	void SelectPlanet(ESkyburnProtocolPlanet Planet);
	void UpdateCamera(float DeltaSeconds);
	ESkyburnProtocolPlanet PlanetFromComponent(const UPrimitiveComponent* Component) const;
	FText AvailabilityFor(ESkyburnProtocolPlanet Planet) const;
	FText NameFor(ESkyburnProtocolPlanet Planet) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> MapCamera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HavenPlanet;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HomesteadPlanet;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> AshwakePlanet;

	UPROPERTY() TWeakObjectPtr<APlayerController> ViewingController;
	UPROPERTY() TObjectPtr<USkyburnProtocolStarMapOverlayWidget> Overlay;

	FVector OverviewLocation = FVector(-1800.f, 0.f, 420.f);
	FRotator OverviewRotation = FRotator(-8.f, 0.f, 0.f);
	FVector CameraTargetLocation = FVector(-1800.f, 0.f, 420.f);
	FRotator CameraTargetRotation = FRotator(-8.f, 0.f, 0.f);

	bool bOpen = false;
	bool bZoomed = false;
	ESkyburnProtocolPlanet SelectedPlanet = ESkyburnProtocolPlanet::Haven;
	ESkyburnProtocolPlanet HoveredPlanet = ESkyburnProtocolPlanet::Haven;
	bool bHasHover = false;
};
