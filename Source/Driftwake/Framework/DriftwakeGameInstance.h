// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakeGameInstance.generated.h"

class UDriftwakeDataCatalog;
class UStarMapSubsystem;

UCLASS(Config = Game)
class DRIFTWAKE_API UDriftwakeGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	UDriftwakeDataCatalog* GetCatalog();

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Driftwake")
	int32 StartingCurrency = 250;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Driftwake")
	float LootBagDespawnSeconds = 300.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Driftwake")
	float RespawnBaseSeconds = 15.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Driftwake")
	float RespawnSecondsPerDeath = 10.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Driftwake")
	float RespawnResetIdleSeconds = 300.f;

protected:
	UPROPERTY()
	TObjectPtr<UDriftwakeDataCatalog> Catalog;
};
