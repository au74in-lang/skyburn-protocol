// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/VaultComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "MotionWarpingComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

UVaultComponent::UVaultComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UVaultComponent::TryVault()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !Character->GetWorld())
	{
		return false;
	}

	const FVector Start = Character->GetActorLocation();
	const FVector Forward = Character->GetActorForwardVector();
	const FVector Chest = Start + FVector(0.f, 0.f, 20.f);

	FHitResult WallHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolVault), false, Character);
	const bool bWall = Character->GetWorld()->LineTraceSingleByChannel(
		WallHit, Chest, Chest + Forward * TraceDistance, ECC_Visibility, Params);

	if (!bWall)
	{
		return false;
	}

	const FVector LedgeProbe = WallHit.ImpactPoint + Forward * 40.f + FVector(0.f, 0.f, MaxVaultHeight);
	FHitResult LedgeHit;
	const bool bLedge = Character->GetWorld()->LineTraceSingleByChannel(
		LedgeHit, LedgeProbe, LedgeProbe - FVector(0.f, 0.f, MaxVaultHeight + 20.f), ECC_Visibility, Params);

	if (!bLedge)
	{
		return false;
	}

	const float Height = LedgeHit.ImpactPoint.Z - (Start.Z - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (Height < MinVaultHeight || Height > MaxVaultHeight)
	{
		return false;
	}

	const FVector Dest = LedgeHit.ImpactPoint + FVector(0.f, 0.f, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.f) + Forward * 30.f;
	if (ASkyburnProtocolCharacter* DriftChar = Cast<ASkyburnProtocolCharacter>(Character))
	{
		if (UMotionWarpingComponent* Warp = DriftChar->GetMotionWarping())
		{
			Warp->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("VaultTarget"), Dest, Character->GetActorRotation());
		}
	}
	Character->SetActorLocation(Dest, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
	{
		Move->Velocity = Forward * 200.f;
	}
	return true;
}
