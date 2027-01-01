// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/Animation/SkyburnProtocolAnimInstance.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void USkyburnProtocolAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
}

void USkyburnProtocolAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnerCharacter)
	{
		OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
	}
	if (!OwnerCharacter)
	{
		return;
	}

	const FVector Velocity = OwnerCharacter->GetVelocity();
	Speed = Velocity.Size2D();
	VerticalSpeed = Velocity.Z;
	Direction = UKismetMathLibrary::NormalizedDeltaRotator(Velocity.Rotation(), OwnerCharacter->GetActorRotation()).Yaw;

	if (const UCharacterMovementComponent* Move = OwnerCharacter->GetCharacterMovement())
	{
		bIsInAir = Move->IsFalling();
		bIsCrouched = Move->IsCrouching();
	}

	if (const ASkyburnProtocolCharacter* DriftChar = Cast<ASkyburnProtocolCharacter>(OwnerCharacter))
	{
		bIsSprinting = DriftChar->IsSprinting();
		bIsADS = DriftChar->IsADS();
		bIsVaulting = DriftChar->IsVaulting();
		bHitReact = DriftChar->IsHitReacting();
	}

	FootIKAlpha = (bIsInAir || bIsVaulting) ? 0.f : 1.f;
}
