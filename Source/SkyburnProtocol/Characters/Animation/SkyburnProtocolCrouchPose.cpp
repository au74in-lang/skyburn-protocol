// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Animation/SkyburnProtocolCrouchPose.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimTypes.h"
#include "Animation/AnimationAsset.h"
#include "BoneIndices.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameFramework/Character.h"
#include "Modules/ModuleManager.h"
#include "HAL/PlatformTime.h"

namespace
{
	bool bSearched = false;
	bool bLoggedPose = false;
	TWeakObjectPtr<UAnimSequence> CachedIdle;
	TWeakObjectPtr<UAnimSequence> CachedWalk;
	TWeakObjectPtr<UAnimSequence> CachedWalkBwd;
	TWeakObjectPtr<UAnimSequence> CachedWalkLeft;
	TWeakObjectPtr<UAnimSequence> CachedWalkRight;

	// Authored ground speed of a clip from its root motion (cm/s). Falls back to a typical crouch-walk speed.
	float ClipAuthoredSpeed(UAnimSequence* Clip, float Fallback)
	{
		if (!Clip || Clip->GetPlayLength() <= KINDA_SMALL_NUMBER)
		{
			return Fallback;
		}
		const FTransform RootMotion = Clip->ExtractRootMotionFromRange(0.0, Clip->GetPlayLength(), FAnimExtractContext());
		const float Dist = RootMotion.GetTranslation().Size2D();
		const float Speed = Dist / Clip->GetPlayLength();
		return Speed > 20.f ? Speed : Fallback;
	}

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

	bool BlendTowardClip(USkeletalMeshComponent* MeshComp, TArray<FTransform>& CS, UAnimSequence* Clip, float ClipTime, float Alpha)
	{
		if (!MeshComp || !Clip || Alpha <= KINDA_SMALL_NUMBER)
		{
			return false;
		}
		const USkeletalMesh* Mesh = MeshComp->GetSkeletalMeshAsset();
		const USkeleton* Skeleton = Mesh ? Mesh->GetSkeleton() : nullptr;
		const USkeleton* ClipSkeleton = Clip->GetSkeleton();
		if (!Mesh || !Skeleton || !ClipSkeleton)
		{
			return false;
		}
		if (ClipSkeleton != Skeleton && ClipSkeleton->GetReferenceSkeleton().GetNum() != Skeleton->GetReferenceSkeleton().GetNum())
		{
			UE_LOG(LogTemp, Warning, TEXT("CROUCHANIM skeleton mismatch clip=%s"), *Clip->GetName());
			return false;
		}

		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		const float Length = Clip->GetPlayLength();
		const double Time = Length > KINDA_SMALL_NUMBER ? FMath::Fmod(ClipTime, Length) : 0.0;
		TArray<FTransform> Local;
		Local.SetNum(Ref.GetNum());
		for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
		{
			const int32 SkelIndex = ClipSkeleton->GetReferenceSkeleton().FindBoneIndex(Ref.GetBoneName(Index));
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

		// Crouch walk clips carry root translation. Left in, the blended mesh slides away from the capsule
		// (forward: character runs away from the camera; back: camera appears to pull away and up) and snaps back on stop.
		// Lock the root to its reference position so the crouch pose stays on the capsule.
		if (ClipCS.Num() > 0)
		{
			const FVector RefRoot = Ref.GetRefBonePose()[0].GetLocation();
			FVector RootDelta = ClipCS[0].GetLocation() - RefRoot;
			RootDelta.Z = 0.f;
			if (!RootDelta.IsNearlyZero())
			{
				for (int32 Index = 0; Index < ClipCS.Num(); ++Index)
				{
					ClipCS[Index].AddToTranslation(-RootDelta);
				}
			}
		}
		const int32 Count = FMath::Min(CS.Num(), ClipCS.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			CS[Index].Blend(CS[Index], ClipCS[Index], Alpha);
		}
		return Count > 0;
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
	AssetRegistryModule.Get().GetAssetsByPath(FName(TEXT("/Game/Models")), Assets, true);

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

	// Prefer IK-retargeted Pilot crouch clips (matching SKM_Pilot_Male_Skeleton), falling back to Mover Examples Mannequin clips.
	if (UAnimSequence* PilotIdle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pilot_MM_Unarmed_Crouch_Idle.Pilot_MM_Unarmed_Crouch_Idle"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Idle = PilotIdle;
	}
	if (UAnimSequence* PilotWalk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pilot_MM_Unarmed_Crouch_Walk_Fwd.Pilot_MM_Unarmed_Crouch_Walk_Fwd"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Walk = PilotWalk;
	}
	if (!Idle)
	{
		Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Idle.MM_Unarmed_Crouch_Idle"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (!Walk)
	{
		Walk = LoadObject<UAnimSequence>(nullptr, TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Walk_Fwd.MM_Unarmed_Crouch_Walk_Fwd"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	CachedWalkBwd = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pilot_MM_Unarmed_Crouch_Walk_Bwd.Pilot_MM_Unarmed_Crouch_Walk_Bwd"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!CachedWalkBwd.IsValid())
	{
		CachedWalkBwd = LoadObject<UAnimSequence>(nullptr, TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Walk_Bwd.MM_Unarmed_Crouch_Walk_Bwd"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	CachedWalkLeft = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pilot_MM_Unarmed_Crouch_Walk_Left.Pilot_MM_Unarmed_Crouch_Walk_Left"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!CachedWalkLeft.IsValid())
	{
		CachedWalkLeft = LoadObject<UAnimSequence>(nullptr, TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Walk_Left.MM_Unarmed_Crouch_Walk_Left"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	CachedWalkRight = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pilot_MM_Unarmed_Crouch_Walk_Right.Pilot_MM_Unarmed_Crouch_Walk_Right"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!CachedWalkRight.IsValid())
	{
		CachedWalkRight = LoadObject<UAnimSequence>(nullptr, TEXT("/MoverExamples/Characters/Mannequins/Animations/Manny/MM_Unarmed_Crouch_Walk_Right.MM_Unarmed_Crouch_Walk_Right"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	UE_LOG(LogTemp, Log, TEXT("CROUCHANIM idle=%s walk=%s bwd=%s left=%s right=%s"), Idle ? *Idle->GetPathName() : TEXT("none"), Walk ? *Walk->GetPathName() : TEXT("none"),
		CachedWalkBwd.IsValid() ? TEXT("yes") : TEXT("no"), CachedWalkLeft.IsValid() ? TEXT("yes") : TEXT("no"), CachedWalkRight.IsValid() ? TEXT("yes") : TEXT("no"));

	CachedIdle = Idle;
	CachedWalk = Walk;
	OutIdle = Idle;
	OutWalk = Walk;
}


float SkyburnProtocolCrouchPose::GetCrouchLocomotionPlayRate(const FVector& LocalVelocity, UAnimSequence* WalkClip)
{
	UAnimSequence* Clip = WalkClip;
	if (FMath::Abs(LocalVelocity.X) >= FMath::Abs(LocalVelocity.Y))
	{
		if (LocalVelocity.X < 0.f && CachedWalkBwd.IsValid())
		{
			Clip = CachedWalkBwd.Get();
		}
	}
	else if (LocalVelocity.Y > 0.f && CachedWalkRight.IsValid())
	{
		Clip = CachedWalkRight.Get();
	}
	else if (LocalVelocity.Y < 0.f && CachedWalkLeft.IsValid())
	{
		Clip = CachedWalkLeft.Get();
	}
	const float Authored = ClipAuthoredSpeed(Clip, 150.f);
	const float StrideStretch = 1.45f;
	return FMath::Clamp(LocalVelocity.Size2D() / FMath::Max(Authored * StrideStretch, 1.f), 0.3f, 1.6f);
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

	// This runs from OnBoneTransformsFinalized, after the double buffers flip, so the editable
	// buffer is the previous frame and is overwritten before it is drawn. Edit the rendered buffer instead.
	TArray<FTransform>& CS = const_cast<TArray<FTransform>&>(MeshComp->GetComponentSpaceTransforms());
	if (CS.Num() == 0)
	{
		return;
	}

	const float Speed = Character->GetVelocity().Size2D();
	// Directional crouch locomotion: use the matching backward / strafe clip when the velocity is not forward.
	UAnimSequence* DirClip = WalkClip;
	{
		const FVector LocalVel = Character->GetActorTransform().InverseTransformVectorNoScale(Character->GetVelocity());
		if (FMath::Abs(LocalVel.X) >= FMath::Abs(LocalVel.Y))
		{
			if (LocalVel.X < 0.f && CachedWalkBwd.IsValid())
			{
				DirClip = CachedWalkBwd.Get();
			}
		}
		else if (LocalVel.Y > 0.f && CachedWalkRight.IsValid())
		{
			DirClip = CachedWalkRight.Get();
		}
		else if (LocalVel.Y < 0.f && CachedWalkLeft.IsValid())
		{
			DirClip = CachedWalkLeft.Get();
		}
	}
	if (DirClip)
	{
		WalkClip = DirClip;
	}
	UAnimSequence* Clip = (Speed > 40.f && WalkClip) ? WalkClip : IdleClip;
	// Moderate crouch: blend only partway toward the deep squat clip.
	const float Depth = 0.75f;
	const float PoseAlpha = Alpha * Depth;
	// Crossfade idle <-> walk crouch over ~0.2 s so the transition does not snap.
	static float WalkWeight = 0.f;
	static double LastApplyTime = -1.0;
	const double Now = FPlatformTime::Seconds();
	const float Dt = (LastApplyTime < 0.0) ? 0.f : static_cast<float>(FMath::Clamp(Now - LastApplyTime, 0.0, 0.1));
	LastApplyTime = Now;
	const float WalkTarget = (Speed > 40.f && WalkClip && IdleClip) ? 1.f : 0.f;
	WalkWeight = FMath::FInterpConstantTo(WalkWeight, WalkTarget, Dt, 1.f / 0.2f);
	bool bIdleClipApplied = false;
	if (Clip && Speed <= 40.f)
	{
		bIdleClipApplied = BlendTowardClip(MeshComp, CS, Clip, ClipTime, PoseAlpha);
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

	bool bClipApplied = false;
	if (Clip)
	{
		// Idle clip already blended above when standing still; blend the walk clip while moving.
		if (!(Speed <= 40.f))
		{
			bClipApplied = BlendTowardClip(MeshComp, CS, Clip, ClipTime, PoseAlpha);
		}
		else
		{
			bClipApplied = bIdleClipApplied;
		}
	}
	if (!bClipApplied)
	{
		// Safe fallback: never use the old procedural pose (it leaned the torso back and twisted the ankles).
		// Drop the pelvis and upper body, bend the knees toward the character's forward, keep the feet planted and flat.
		const FVector Fwd = MeshComp->GetComponentTransform().InverseTransformVectorNoScale(Character->GetActorForwardVector()).GetSafeNormal2D();
		TArray<int32> PelvisChain;
		CollectDescendants(Ref, Pelvis, PelvisChain);
		TArray<int32> LegBones;
		for (const int32 Leg : { ThighL, ThighR })
		{
			TArray<int32> Chain;
			CollectDescendants(Ref, Leg, Chain);
			LegBones.Append(Chain);
		}
		const FVector Drop(0.f, 0.f, -32.f * Alpha);
		for (const int32 Index : PelvisChain)
		{
			if (!LegBones.Contains(Index))
			{
				OffsetBones(CS, TArray<int32>{ Index }, Drop);
			}
		}
		auto BendLeg = [&](int32 Thigh, int32 Calf, int32 Foot)
		{
			const FVector Hip = CS[Thigh].GetLocation();
			const FVector Planted = CS[Foot].GetLocation();
			const FQuat FootRot = CS[Foot].GetRotation();
			const float Upper = FVector::Dist(Hip, CS[Calf].GetLocation());
			const float Lower = FVector::Dist(CS[Calf].GetLocation(), Planted);
			FVector ToFoot = Planted - Hip;
			const float Dist = ToFoot.Size();
			if (Upper < 1.f || Lower < 1.f || Dist < 1.f)
			{
				return;
			}
			const FVector Dir = ToFoot / Dist;
			FVector Pole = Fwd - Dir * FVector::DotProduct(Fwd, Dir);
			if (!Pole.Normalize())
			{
				return;
			}
			const float CosA = FMath::Clamp((Upper * Upper + Dist * Dist - Lower * Lower) / (2.f * Upper * Dist), -1.f, 1.f);
			const float SinA = FMath::Sqrt(FMath::Max(0.f, 1.f - CosA * CosA));
			const FVector Knee = Hip + Dir * (CosA * Upper) + Pole * (SinA * Upper);
			AimBone(CS, Ref, Thigh, Calf, Knee);
			AimBone(CS, Ref, Calf, Foot, Planted);
			CS[Foot].SetLocation(Planted);
			CS[Foot].SetRotation(FootRot);
		};
		BendLeg(ThighL, CalfL, FootL);
		BendLeg(ThighR, CalfR, FootR);
		if (Spine != INDEX_NONE && !Fwd.IsNearlyZero())
		{
			// Small forward lean only: rotate the spine chain around the axis that tips +Z toward forward.
			const FVector Axis = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal();
			const FQuat Lean(Axis, FMath::DegreesToRadians(-8.f * Alpha));
			const FVector Test = Lean.RotateVector(FVector::UpVector);
			const FQuat UseLean = (FVector::DotProduct(Test, Fwd) >= 0.f) ? Lean : FQuat(Axis, FMath::DegreesToRadians(8.f * Alpha));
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
				CS[Index].SetLocation(Pivot + UseLean.RotateVector(Rel));
				CS[Index].SetRotation(UseLean * CS[Index].GetRotation());
			}
		}
	}

	if (bClipApplied && IdleClip && WalkClip && WalkWeight > KINDA_SMALL_NUMBER && Speed <= 40.f)
	{
		BlendTowardClip(MeshComp, CS, WalkClip, ClipTime, PoseAlpha * WalkWeight);
	}
	else if (bClipApplied && IdleClip && WalkClip && WalkWeight < 1.f - KINDA_SMALL_NUMBER && Speed > 40.f)
	{
		// Moving: walk clip was applied; ease from idle by blending idle back in while WalkWeight rises.
		BlendTowardClip(MeshComp, CS, IdleClip, ClipTime, PoseAlpha * (1.f - WalkWeight));
	}

	// Crouch walking sits ~7 cm lower than idle crouch (idle stays at depth 0.75).
	// Pelvis and upper body drop; legs re-solve to the planted feet so they do not slide or clip.
	if (bClipApplied && WalkWeight > KINDA_SMALL_NUMBER)
	{
		const FVector FootLNow = CS[FootL].GetLocation();
		const FVector FootRNow = CS[FootR].GetLocation();
		const FQuat FootLNowRot = CS[FootL].GetRotation();
		const FQuat FootRNowRot = CS[FootR].GetRotation();
		const FVector ExtraDrop(0.f, 0.f, -7.f * WalkWeight * Alpha);
		TArray<int32> PelvisAll;
		CollectDescendants(Ref, Pelvis, PelvisAll);
		for (const int32 Index : PelvisAll)
		{
			OffsetBones(CS, TArray<int32>{ Index }, ExtraDrop);
		}
		auto Replant = [&](int32 Thigh, int32 Calf, int32 Foot, const FVector& Planted, const FQuat& PlantRot)
		{
			FVector Knee;
			FVector SolvedFoot;
			if (SolveTwoBone(CS[Thigh].GetLocation(), CS[Calf].GetLocation(), CS[Foot].GetLocation(), Planted, Knee, SolvedFoot))
			{
				AimBone(CS, Ref, Thigh, Calf, Knee);
				AimBone(CS, Ref, Calf, Foot, SolvedFoot);
			}
			CS[Foot].SetLocation(Planted);
			CS[Foot].SetRotation(PlantRot);
		};
		Replant(ThighL, CalfL, FootL, FootLNow, FootLNowRot);
		Replant(ThighR, CalfR, FootR, FootRNow, FootRNowRot);
		static float LastLoggedWalkPelvis = -1.f;
		if (WalkWeight > 0.99f && FMath::Abs(CS[Pelvis].GetLocation().Z - LastLoggedWalkPelvis) > 1.f)
		{
			LastLoggedWalkPelvis = CS[Pelvis].GetLocation().Z;
			UE_LOG(LogTemp, Log, TEXT("CROUCHWALK pelvisZ=%.1f walkWeight=%.2f"), LastLoggedWalkPelvis, WalkWeight);
		}
	}

	// Crouch idle = taking a knee: right knee on the ground, left foot planted forward, torso upright.
	// Weight fades out as the crouch walk fades in (WalkWeight, ~0.2 s) and with the crouch blend (Alpha).
	const float KneelWeight = Alpha * (1.f - WalkWeight);
	if (KneelWeight > KINDA_SMALL_NUMBER)
	{
		const FTransform& CompToWorld = MeshComp->GetComponentTransform();
		FVector Fwd = CompToWorld.InverseTransformVectorNoScale(Character->GetActorForwardVector()).GetSafeNormal2D();
		FVector Right = CompToWorld.InverseTransformVectorNoScale(Character->GetActorRightVector()).GetSafeNormal2D();
		if (Fwd.IsNearlyZero()) { Fwd = FVector::ForwardVector; }
		if (Right.IsNearlyZero()) { Right = FVector::RightVector; }
		const float GroundZ = FMath::Min(CS[FootL].GetLocation().Z, CS[FootR].GetLocation().Z);

		const FVector FootL0 = CS[FootL].GetLocation();
		const FVector FootR0 = CS[FootR].GetLocation();
		const FQuat FootLRot0 = CS[FootL].GetRotation();
		const FQuat FootRRot0 = CS[FootR].GetRotation();

		// Lower the pelvis toward kneel height (~42 cm above the ground).
		const float PelvisZ = CS[Pelvis].GetLocation().Z;
		const float TargetPelvisZ = GroundZ + 42.f;
		const float DropZ = FMath::Min(0.f, TargetPelvisZ - PelvisZ) * KneelWeight;
		TArray<int32> PelvisChain;
		CollectDescendants(Ref, Pelvis, PelvisChain);
		TArray<int32> LegBones;
		for (const int32 Leg : { ThighL, ThighR })
		{
			TArray<int32> Chain;
			CollectDescendants(Ref, Leg, Chain);
			LegBones.Append(Chain);
		}
		for (const int32 Index : PelvisChain)
		{
			if (!LegBones.Contains(Index))
			{
				OffsetBones(CS, TArray<int32>{ Index }, FVector(0.f, 0.f, DropZ));
			}
		}

		auto SolveTo = [&](int32 Thigh, int32 Calf, int32 Foot, const FVector& Target, const FQuat& Rot)
		{
			FVector Knee, SolvedFoot;
			if (SolveTwoBone(CS[Thigh].GetLocation(), CS[Calf].GetLocation(), CS[Foot].GetLocation(), Target, Knee, SolvedFoot))
			{
				AimBone(CS, Ref, Thigh, Calf, Knee);
				AimBone(CS, Ref, Calf, Foot, SolvedFoot);
			}
			CS[Foot].SetLocation(Target);
			CS[Foot].SetRotation(Rot);
		};

		// Left foot forward and planted.
		FVector LeftTarget = FootL0 + Fwd * 30.f;
		LeftTarget.Z = GroundZ;
		LeftTarget = FMath::Lerp(FootL0, LeftTarget, KneelWeight);
		SolveTo(ThighL, CalfL, FootL, LeftTarget, FootLRot0);

		// Right knee down: put the right foot back and low so the knee rests near the ground behind the hip.
		const FVector HipR = CS[ThighR].GetLocation();
		FVector KneeTarget = HipR - Fwd * 6.f + Right * 4.f;
		KneeTarget.Z = GroundZ + 9.f;
		FVector RightFootTarget = KneeTarget - Fwd * 36.f;
		RightFootTarget.Z = GroundZ + 6.f;
		// Blend targets from the current pose.
		const FVector KneeNow = CS[CalfR].GetLocation();
		KneeTarget = FMath::Lerp(KneeNow, KneeTarget, KneelWeight);
		RightFootTarget = FMath::Lerp(FootR0, RightFootTarget, KneelWeight);
		AimBone(CS, Ref, ThighR, CalfR, KneeTarget);
		AimBone(CS, Ref, CalfR, FootR, RightFootTarget);
		CS[FootR].SetLocation(RightFootTarget);

		// Keep the torso upright: undo lean by aligning spine up if needed is skipped; the crouch clip is already fairly upright.
		static bool bLoggedKneel = false;
		if (!bLoggedKneel && KneelWeight > 0.99f)
		{
			bLoggedKneel = true;
			UE_LOG(LogTemp, Log, TEXT("KNEEL pelvisZ=%.1f kneeRZ=%.1f footLZ=%.1f groundZ=%.1f"), CS[Pelvis].GetLocation().Z, CS[CalfR].GetLocation().Z, CS[FootL].GetLocation().Z, GroundZ);
		}
	}

	// Crouch walk: lengthen the stride (wide low gait) by stretching each foot's offset from the pelvis along the ground.
	if (bClipApplied && WalkWeight > KINDA_SMALL_NUMBER && Speed > 40.f)
	{
		const FVector PelvisLoc = CS[Pelvis].GetLocation();
		const float Stretch = 1.f + 0.45f * WalkWeight;
		auto StretchFoot = [&](int32 Thigh, int32 Calf, int32 Foot)
		{
			const FVector FootLoc = CS[Foot].GetLocation();
			const FQuat Rot = CS[Foot].GetRotation();
			FVector Off = FootLoc - PelvisLoc;
			const float Z = Off.Z;
			Off.Z = 0.f;
			FVector Target = PelvisLoc + Off * Stretch;
			Target.Z = FootLoc.Z;
			FVector Knee, Solved;
			if (SolveTwoBone(CS[Thigh].GetLocation(), CS[Calf].GetLocation(), FootLoc, Target, Knee, Solved))
			{
				AimBone(CS, Ref, Thigh, Calf, Knee);
				AimBone(CS, Ref, Calf, Foot, Solved);
			}
			CS[Foot].SetLocation(Target);
			CS[Foot].SetRotation(Rot);
		};
		StretchFoot(ThighL, CalfL, FootL);
		StretchFoot(ThighR, CalfR, FootR);
	}

	static bool bLoggedSource = false;
	if (!bLoggedSource)
	{
		bLoggedSource = true;
		UE_LOG(LogTemp, Log, TEXT("CROUCHANIM source=%s clip=%s"), bClipApplied ? TEXT("clip") : TEXT("fallback"), Clip ? *Clip->GetName() : TEXT("none"));
	}

	static float LastLoggedAlpha = -1.f;
	if (!bLoggedPose || FMath::Abs(Alpha - LastLoggedAlpha) > 0.25f)
	{
		bLoggedPose = true;
		LastLoggedAlpha = Alpha;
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
