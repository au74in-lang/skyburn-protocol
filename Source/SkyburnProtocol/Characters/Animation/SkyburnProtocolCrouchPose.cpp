// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Animation/SkyburnProtocolCrouchPose.h"
#include "Animation/AnimSequence.h"
#include "BoneIndices.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameFramework/Character.h"
#include "Modules/ModuleManager.h"

namespace
{
	bool bSearched = false;
	bool bLoggedPose = false;
	TWeakObjectPtr<UAnimSequence> CachedIdle;
	TWeakObjectPtr<UAnimSequence> CachedWalk;

	int32 BoneIndex(const USkeletalMeshComponent* MeshComp, FName BoneName)
	{
		return MeshComp ? MeshComp->GetBoneIndex(BoneName) : INDEX_NONE;
	}

	void CollectDescendants(const FReferenceSkeleton& Ref, int32 Root, TArray<int32>& OutBones)
	{
		OutBones.Reset();
		if (Root == INDEX_NONE)
		{
			return;
		}
		OutBones.Add(Root);
		for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
		{
			int32 Parent = Ref.GetParentIndex(Index);
			while (Parent != INDEX_NONE)
			{
				if (Parent == Root)
				{
					OutBones.Add(Index);
					break;
				}
				Parent = Ref.GetParentIndex(Parent);
			}
		}
	}

	void OffsetBones(TArray<FTransform>& CS, const TArray<int32>& Bones, const FVector& Delta)
	{
		for (const int32 Index : Bones)
		{
			if (CS.IsValidIndex(Index))
			{
				CS[Index].AddToTranslation(Delta);
			}
		}
	}

	bool SolveTwoBone(const FVector& Hip, const FVector& Knee, const FVector& Foot, const FVector& Target, FVector& OutKnee, FVector& OutFoot)
	{
		const float Upper = FVector::Dist(Hip, Knee);
		const float Lower = FVector::Dist(Knee, Foot);
		if (Upper < 1.f || Lower < 1.f)
		{
			return false;
		}

		FVector ToTarget = Target - Hip;
		float Dist = ToTarget.Size();
		const float MaxReach = Upper + Lower - 0.5f;
		const float MinReach = FMath::Abs(Upper - Lower) + 0.5f;
		Dist = FMath::Clamp(Dist, MinReach, MaxReach);
		const FVector Dir = ToTarget.GetSafeNormal();
		if (Dir.IsNearlyZero())
		{
			return false;
		}

		FVector Pole = Knee - Hip;
		Pole -= Dir * FVector::DotProduct(Pole, Dir);
		if (!Pole.Normalize())
		{
			Pole = FVector::CrossProduct(Dir, FVector::RightVector).GetSafeNormal();
		}

		const float CosAngle = FMath::Clamp((Upper * Upper + Dist * Dist - Lower * Lower) / (2.f * Upper * Dist), -1.f, 1.f);
		const float SinAngle = FMath::Sqrt(FMath::Max(0.f, 1.f - CosAngle * CosAngle));
		OutKnee = Hip + Dir * (CosAngle * Upper) + Pole * (SinAngle * Upper);
		OutFoot = Hip + Dir * Dist;
		return true;
	}

	void AimBone(TArray<FTransform>& CS, const FReferenceSkeleton& Ref, int32 Bone, int32 Child, const FVector& NewChildLocation)
	{
		if (!CS.IsValidIndex(Bone) || !CS.IsValidIndex(Child))
		{
			return;
		}

		const FVector OldDir = (CS[Child].GetLocation() - CS[Bone].GetLocation()).GetSafeNormal();
		const FVector NewDir = (NewChildLocation - CS[Bone].GetLocation()).GetSafeNormal();
		if (OldDir.IsNearlyZero() || NewDir.IsNearlyZero())
		{
			return;
		}

		const FQuat Delta = FQuat::FindBetweenNormals(OldDir, NewDir);
		TArray<int32> Chain;
		CollectDescendants(Ref, Bone, Chain);
		const FVector Pivot = CS[Bone].GetLocation();
		for (const int32 Index : Chain)
		{
			if (Index == Bone || !CS.IsValidIndex(Index))
			{
				continue;
			}
			const FVector Rel = CS[Index].GetLocation() - Pivot;
			CS[Index].SetLocation(Pivot + Delta.RotateVector(Rel));
			CS[Index].SetRotation(Delta * CS[Index].GetRotation());
		}
		CS[Bone].SetRotation(Delta * CS[Bone].GetRotation());
	}

	void PlantLeg(TArray<FTransform>& CS, const FReferenceSkeleton& Ref, int32 Thigh, int32 Calf, int32 Foot, const FVector& PlantedFoot)
	{
		if (!CS.IsValidIndex(Thigh) || !CS.IsValidIndex(Calf) || !CS.IsValidIndex(Foot))
		{
			return;
		}

		FVector Knee;
		FVector SolvedFoot;
		if (!SolveTwoBone(CS[Thigh].GetLocation(), CS[Calf].GetLocation(), CS[Foot].GetLocation(), PlantedFoot, Knee, SolvedFoot))
		{
			return;
		}

		AimBone(CS, Ref, Thigh, Calf, Knee);
		AimBone(CS, Ref, Calf, Foot, SolvedFoot);
		CS[Foot].SetLocation(PlantedFoot);
	}

	void BlendTowardClip(USkeletalMeshComponent* MeshComp, TArray<FTransform>& CS, UAnimSequence* Clip, float ClipTime, float Alpha)
	{
		if (!MeshComp || !Clip || Alpha <= KINDA_SMALL_NUMBER)
		{
			return;
		}
		const USkeletalMesh* Mesh = MeshComp->GetSkeletalMeshAsset();
		const USkeleton* Skeleton = Mesh ? Mesh->GetSkeleton() : nullptr;
		if (!Mesh || !Skeleton || Clip->GetSkeleton() != Skeleton)
		{
			return;
		}

		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		const float Length = Clip->GetPlayLength();
		const double Time = Length > KINDA_SMALL_NUMBER ? FMath::Fmod(ClipTime, Length) : 0.0;
		TArray<FTransform> Local;
		Local.SetNum(Ref.GetNum());
		for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
		{
			const int32 SkelIndex = Skeleton->GetReferenceSkeleton().FindBoneIndex(Ref.GetBoneName(Index));
			if (SkelIndex == INDEX_NONE)
			{
				Local[Index] = Ref.GetRefBonePose()[Index];
				continue;
			}
			Clip->GetBoneTransform(Local[Index], FSkeletonPoseBoneIndex(SkelIndex), Time, false);
		}

		TArray<FTransform> ClipCS;
		ClipCS.SetNum(Ref.GetNum());
		for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
		{
			const int32 Parent = Ref.GetParentIndex(Index);
			ClipCS[Index] = Parent == INDEX_NONE ? Local[Index] : Local[Index] * ClipCS[Parent];
		}

		const int32 Count = FMath::Min(CS.Num(), ClipCS.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			CS[Index].Blend(CS[Index], ClipCS[Index], Alpha);
		}
	}
}

void SkyburnProtocolCrouchPose::SearchCrouchSequences(UAnimSequence*& OutIdle, UAnimSequence*& OutWalk)
{
	OutIdle = CachedIdle.Get();
	OutWalk = CachedWalk.Get();
	if (bSearched)
	{
		return;
	}
	bSearched = true;

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	TArray<FAssetData> Assets;
	AssetRegistryModule.Get().GetAssetsByPath(FName(TEXT("/Game/Characters/Mannequins")), Assets, true);

	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
	for (const FAssetData& Asset : Assets)
	{
		if (Asset.AssetClassPath.GetAssetName() != TEXT("AnimSequence"))
		{
			continue;
		}
		const FString Name = Asset.AssetName.ToString();
		if (!Name.Contains(TEXT("Crouch"), ESearchCase::IgnoreCase))
		{
			continue;
		}
		UAnimSequence* Seq = Cast<UAnimSequence>(Asset.GetAsset());
		if (!Seq)
		{
			continue;
		}
		UE_LOG(LogTemp, Log, TEXT("CROUCHANIM found=%s"), *Seq->GetPathName());
		if (!Idle && Name.Contains(TEXT("Idle"), ESearchCase::IgnoreCase))
		{
			Idle = Seq;
		}
		else if (!Walk && Name.Contains(TEXT("Walk"), ESearchCase::IgnoreCase))
		{
			Walk = Seq;
		}
	}

	if (!Idle && !Walk)
	{
		UE_LOG(LogTemp, Log, TEXT("CROUCHANIM found=none"));
	}

	CachedIdle = Idle;
	CachedWalk = Walk;
	OutIdle = Idle;
	OutWalk = Walk;
}

void SkyburnProtocolCrouchPose::Apply(USkeletalMeshComponent* MeshComp, ACharacter* Character, float Alpha, UAnimSequence* IdleClip, UAnimSequence* WalkClip, float ClipTime)
{
	if (!MeshComp || !Character || Alpha <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	USkeletalMesh* Mesh = MeshComp->GetSkeletalMeshAsset();
	if (!Mesh)
	{
		return;
	}

	TArray<FTransform>& CS = MeshComp->GetEditableComponentSpaceTransforms();
	if (CS.Num() == 0)
	{
		return;
	}

	const float Speed = Character->GetVelocity().Size2D();
	UAnimSequence* Clip = (Speed > 40.f && WalkClip) ? WalkClip : IdleClip;
	if (Clip && Speed <= 40.f)
	{
		BlendTowardClip(MeshComp, CS, Clip, ClipTime, Alpha);
	}

	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	const int32 Pelvis = BoneIndex(MeshComp, TEXT("pelvis"));
	const int32 Spine = BoneIndex(MeshComp, TEXT("spine_01"));
	const int32 ThighL = BoneIndex(MeshComp, TEXT("thigh_l"));
	const int32 CalfL = BoneIndex(MeshComp, TEXT("calf_l"));
	const int32 FootL = BoneIndex(MeshComp, TEXT("foot_l"));
	const int32 ThighR = BoneIndex(MeshComp, TEXT("thigh_r"));
	const int32 CalfR = BoneIndex(MeshComp, TEXT("calf_r"));
	const int32 FootR = BoneIndex(MeshComp, TEXT("foot_r"));
	if (Pelvis == INDEX_NONE || ThighL == INDEX_NONE || CalfL == INDEX_NONE || FootL == INDEX_NONE
		|| ThighR == INDEX_NONE || CalfR == INDEX_NONE || FootR == INDEX_NONE)
	{
		if (!bLoggedPose)
		{
			bLoggedPose = true;
			UE_LOG(LogTemp, Warning, TEXT("CROUCHPOSE missing mannequin bones"));
		}
		return;
	}

	const FVector FootLPlant = CS[FootL].GetLocation();
	const FVector FootRPlant = CS[FootR].GetLocation();
	const FQuat FootLRot = CS[FootL].GetRotation();
	const FQuat FootRRot = CS[FootR].GetRotation();

	const bool bClipOwnsPose = Clip != nullptr;
	if (bClipOwnsPose && Speed > 40.f)
	{
		BlendTowardClip(MeshComp, CS, Clip, ClipTime, Alpha);
	}
	if (!bClipOwnsPose)
	{
		TArray<int32> PelvisChain;
		CollectDescendants(Ref, Pelvis, PelvisChain);
		const FVector Drop(0.f, 0.f, -SkyburnProtocolConstants::CrouchPelvisDropCm * Alpha);
		OffsetBones(CS, PelvisChain, Drop);

		PlantLeg(CS, Ref, ThighL, CalfL, FootL, FootLPlant);
		PlantLeg(CS, Ref, ThighR, CalfR, FootR, FootRPlant);
		CS[FootL].SetRotation(FootLRot);
		CS[FootR].SetRotation(FootRRot);

		if (Spine != INDEX_NONE)
		{
			const FVector Forward = MeshComp->GetComponentTransform().InverseTransformVectorNoScale(Character->GetActorForwardVector()).GetSafeNormal();
			const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();
			if (!Right.IsNearlyZero())
			{
				const FQuat Lean(Right, FMath::DegreesToRadians(12.f * Alpha));
				TArray<int32> SpineChain;
				CollectDescendants(Ref, Spine, SpineChain);
				const FVector Pivot = CS[Spine].GetLocation();
				for (const int32 Index : SpineChain)
				{
					if (!CS.IsValidIndex(Index))
					{
						continue;
					}
					const FVector Rel = CS[Index].GetLocation() - Pivot;
					CS[Index].SetLocation(Pivot + Lean.RotateVector(Rel));
					CS[Index].SetRotation(Lean * CS[Index].GetRotation());
				}
			}
		}
	}

	if (!bLoggedPose)
	{
		bLoggedPose = true;
		const FVector ThighAxis = (CS[CalfL].GetLocation() - CS[ThighL].GetLocation()).GetSafeNormal();
		const FVector CalfAxis = (CS[FootL].GetLocation() - CS[CalfL].GetLocation()).GetSafeNormal();
		UE_LOG(LogTemp, Log, TEXT("CROUCHPOSE alpha=%.2f pelvisZ=%.1f thighAxis=%s calfAxis=%s clip=%s"),
			Alpha,
			CS[Pelvis].GetLocation().Z,
			*ThighAxis.ToCompactString(),
			*CalfAxis.ToCompactString(),
			Clip ? *Clip->GetName() : TEXT("procedural"));
	}

	MeshComp->MarkRenderDynamicDataDirty();
}
