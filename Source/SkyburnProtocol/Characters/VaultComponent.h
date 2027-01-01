// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VaultComponent.generated.h"

class ACharacter;

UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UVaultComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVaultComponent();

	/** Returns true if a vault started instead of a normal jump. */
	UFUNCTION(BlueprintCallable, Category = "Vault")
	bool TryVault();

protected:
	UPROPERTY(EditAnywhere, Category = "Vault")
	float TraceDistance = 90.f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float MaxVaultHeight = 140.f;

	UPROPERTY(EditAnywhere, Category = "Vault")
	float MinVaultHeight = 40.f;
};
