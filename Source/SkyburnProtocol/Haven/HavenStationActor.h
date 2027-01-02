// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Haven/HavenTypes.h"
#include "HavenStationActor.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;
class UHavenContextPromptWidget;

UCLASS()
class SKYBURNPROTOCOL_API AHavenStationActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHavenStationActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

	FVector GetPromptWorldLocation() const;
	bool IsPromptFocus(const APawn* Viewer) const;
	float GetPromptAlphaFor(const APawn* Viewer) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName StationId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	EHavenStationKind StationKind = EHavenStationKind::CasinoTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FText PromptAction;

protected:
	void SetupPrompt();
	void RefreshPromptFade();
	virtual void HandleInteract(APawn* InstigatorPawn);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UWidgetComponent> PromptWidget;

	UPROPERTY()
	TObjectPtr<UHavenContextPromptWidget> PromptInstance;
};
