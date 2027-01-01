// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class ACharacter;
class UAnimSequence;
class USkeletalMeshComponent;

/** Finds mannequin crouch clips and applies a component-space crouch on top of the current pose. */
namespace SkyburnProtocolCrouchPose
{
	void SearchCrouchSequences(UAnimSequence*& OutIdle, UAnimSequence*& OutWalk);
	void Apply(USkeletalMeshComponent* MeshComp, ACharacter* Character, float Alpha, UAnimSequence* IdleClip, UAnimSequence* WalkClip, float ClipTime);
}
