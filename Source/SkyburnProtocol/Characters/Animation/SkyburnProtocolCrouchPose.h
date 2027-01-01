// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class ACharacter;
class UAnimSequence;
class USkeletalMeshComponent;
struct FVector;

/** Finds mannequin crouch clips and applies a component-space crouch on top of the current pose. */
namespace SkyburnProtocolCrouchPose
{
	void SearchCrouchSequences(UAnimSequence*& OutIdle, UAnimSequence*& OutWalk);
	/** Play rate that keeps the crouch feet planted: ground speed / (clip authored speed * stride stretch). Direction picks the matching clip. */
	float GetCrouchLocomotionPlayRate(const FVector& LocalVelocity, UAnimSequence* WalkClip);
	void Apply(USkeletalMeshComponent* MeshComp, ACharacter* Character, float Alpha, UAnimSequence* IdleClip, UAnimSequence* WalkClip, float ClipTime);
}
