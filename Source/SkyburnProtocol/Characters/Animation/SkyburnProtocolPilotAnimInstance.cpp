// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Animation/SkyburnProtocolPilotAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimTypes.h"
#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "ReferenceSkeleton.h"

void FSkyburnProtocolPilotAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (const USkyburnProtocolPilotAnimInstance* Pilot = Cast<USkyburnProtocolPilotAnimInstance>(InAnimInstance))
	{
		if (Clip != Pilot->Clip)
		{
			Time = 0.f;
		}
		Clip = Pilot->Clip;
		Speed = Pilot->Speed;
	}

	bClipUsable = false;
	if (Clip)
	{
		const float Length = Clip->GetPlayLength();
		Time = Length > KINDA_SMALL_NUMBER ? FMath::Fmod(Time + DeltaSeconds, Length) : 0.f;
		bClipUsable = Length > 0.05f && Clip->GetNumberOfSampledKeys() > 1;
	}
}

static void SkyburnProtocolSetBoneRotation(FPoseContext& Output, const FName& BoneName, const FRotator& Rotation)
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	for (int32 Index = 0; Index < Output.Pose.GetNumBones(); ++Index)
	{
		const FCompactPoseBoneIndex BoneIndex(Index);
		const int32 SkeletonIndex = Bones.GetSkeletonIndex(BoneIndex);
		if (SkeletonIndex != INDEX_NONE && Bones.GetReferenceSkeleton().GetBoneName(SkeletonIndex) == BoneName)
		{
			FTransform& Bone = Output.Pose[BoneIndex];
			Bone.SetRotation(Rotation.Quaternion() * Bone.GetRotation());
			return;
		}
	}
}

bool FSkyburnProtocolPilotAnimProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	if (bClipUsable && Clip)
	{
		FAnimationPoseData PoseData(Output);
		Clip->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Time), true));
	}

	const float Breath = FMath::Sin(Time * 2.2f) * 1.6f;
	SkyburnProtocolSetBoneRotation(Output, TEXT("spine_02"), FRotator(Breath, 0.f, 0.f));

	// Imported idle is nearly static and the bind pose reads as a T-pose, so drop the arms.
	SkyburnProtocolSetBoneRotation(Output, TEXT("upperarm_l"), FRotator(0.f, 0.f, 72.f));
	SkyburnProtocolSetBoneRotation(Output, TEXT("upperarm_r"), FRotator(0.f, 0.f, -72.f));
	SkyburnProtocolSetBoneRotation(Output, TEXT("lowerarm_l"), FRotator(0.f, 0.f, 12.f));
	SkyburnProtocolSetBoneRotation(Output, TEXT("lowerarm_r"), FRotator(0.f, 0.f, -12.f));

	if (Speed > 40.f)
	{
		const float Stride = Speed > 700.f ? 28.f : 18.f;
		const float Phase = Time * (Speed > 700.f ? 10.f : 7.f);
		const float Swing = FMath::Sin(Phase) * Stride;
		SkyburnProtocolSetBoneRotation(Output, TEXT("thigh_l"), FRotator(Swing, 0.f, 0.f));
		SkyburnProtocolSetBoneRotation(Output, TEXT("thigh_r"), FRotator(-Swing, 0.f, 0.f));
		SkyburnProtocolSetBoneRotation(Output, TEXT("calf_l"), FRotator(FMath::Max(0.f, -Swing) * 0.6f, 0.f, 0.f));
		SkyburnProtocolSetBoneRotation(Output, TEXT("calf_r"), FRotator(FMath::Max(0.f, Swing) * 0.6f, 0.f, 0.f));
		SkyburnProtocolSetBoneRotation(Output, TEXT("upperarm_l"), FRotator(-Swing * 0.45f, 0.f, 0.f));
		SkyburnProtocolSetBoneRotation(Output, TEXT("upperarm_r"), FRotator(Swing * 0.45f, 0.f, 0.f));
	}
	return true;
}

void USkyburnProtocolPilotAnimInstance::SetLocomotion(UAnimSequence* InClip, float InSpeed)
{
	Clip = InClip;
	Speed = InSpeed;
}

void USkyburnProtocolPilotAnimInstance::LogClipState(USkeletalMeshComponent* MeshComp, UAnimSequence* InClip) const
{
	const USkeletalMesh* Mesh = MeshComp ? MeshComp->GetSkeletalMeshAsset() : nullptr;
	const USkeleton* MeshSkeleton = Mesh ? Mesh->GetSkeleton() : nullptr;
	const USkeleton* ClipSkeleton = InClip ? InClip->GetSkeleton() : nullptr;
	UE_LOG(LogTemp, Log, TEXT("ANIM meshSkel=%s clipSkel=%s clip=%s length=%.2f keys=%d mode=%d"),
		MeshSkeleton ? *MeshSkeleton->GetName() : TEXT("none"),
		ClipSkeleton ? *ClipSkeleton->GetName() : TEXT("none"),
		InClip ? *InClip->GetName() : TEXT("none"),
		InClip ? InClip->GetPlayLength() : 0.f,
		InClip ? InClip->GetNumberOfSampledKeys() : 0,
		MeshComp ? static_cast<int32>(MeshComp->GetAnimationMode()) : -1);
}

FAnimInstanceProxy* USkyburnProtocolPilotAnimInstance::CreateAnimInstanceProxy()
{
	return new FSkyburnProtocolPilotAnimProxy(this);
}

void USkyburnProtocolPilotAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}
