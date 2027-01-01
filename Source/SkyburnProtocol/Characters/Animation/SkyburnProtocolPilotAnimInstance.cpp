// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Animation/SkyburnProtocolPilotAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimNodeBase.h"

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

bool FSkyburnProtocolPilotAnimProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	if (bClipUsable && Clip)
	{
		FAnimationPoseData PoseData(Output);
		Clip->GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Time), true));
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
