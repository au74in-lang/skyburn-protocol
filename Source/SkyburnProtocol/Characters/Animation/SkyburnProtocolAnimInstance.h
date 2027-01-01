// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SkyburnProtocolAnimInstance.generated.h"

/**
 * C++ animation state for a full-size human character.
 * The Animation Blueprint state machine, blend spaces, FBIK, foot IK,
 * Control Rig, and hit-react montages are authored in the editor and read these values.
 */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Speed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Direction = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float VerticalSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsInAir = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsCrouched = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsSprinting = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsADS = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsVaulting = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bHitReact = false;

	UPROPERTY(BlueprintReadOnly, Category = "IK")
	float FootIKAlpha = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "IK")
	bool bUseFullBodyIK = true;

	UPROPERTY(BlueprintReadOnly, Category = "IK")
	bool bUseControlRig = true;

protected:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;
};
