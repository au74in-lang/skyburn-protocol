// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SkyburnProtocolPilotAnimInstance.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;

/** Plays imported pilot clips, and falls back to a procedural pose when a clip does not deform the mesh. */
USTRUCT()
struct FSkyburnProtocolPilotAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FSkyburnProtocolPilotAnimProxy() = default;
	explicit FSkyburnProtocolPilotAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	TObjectPtr<UAnimSequence> Clip = nullptr;
	float Time = 0.f;
	float Speed = 0.f;
	bool bClipUsable = false;
};

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolPilotAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	void SetLocomotion(UAnimSequence* InClip, float InSpeed);
	void LogClipState(USkeletalMeshComponent* MeshComp, UAnimSequence* InClip) const;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Clip;

	float Speed = 0.f;

	friend struct FSkyburnProtocolPilotAnimProxy;
};
