// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HomesteadPlot.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Walk onto an open plot and press E. Confirm shows what you lose and gain. Ownership is instant. */
UCLASS()
class SKYBURNPROTOCOL_API AHomesteadPlot : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadPlot();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	void BeginClaim(APawn* InstigatorPawn);
	void ConfirmClaim(APawn* InstigatorPawn);

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	FName GetPlotId() const { return PlotId; }

	UFUNCTION(BlueprintCallable, Category = "Homestead")
	void SetPlotId(FName InId) { PlotId = InId; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	int32 ClaimCost = 90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	ESkyburnProtocolHomeTier GrantedTier = ESkyburnProtocolHomeTier::T1;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(EditAnywhere, Replicated, Category = "Homestead")
	FName PlotId = TEXT("Plot_A");

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Homestead")
	bool bOwned = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Homestead")
	FString OwnerName;
};
