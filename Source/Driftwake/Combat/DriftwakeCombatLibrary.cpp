// Copyright Driftwake. All Rights Reserved.

#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Core/DriftwakeDataCatalog.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"
#include "Characters/DriftwakeCharacter.h"

UAbilitySystemComponent* UDriftwakeCombatLibrary::GetASC(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}

	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Actor))
	{
		return ASI->GetAbilitySystemComponent();
	}

	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
}

EDriftwakeHitZone UDriftwakeCombatLibrary::HitZoneFromBone(FName BoneName)
{
	const FString Bone = BoneName.ToString().ToLower();
	if (Bone.Contains(TEXT("head")) || Bone.Contains(TEXT("neck")))
	{
		return EDriftwakeHitZone::Head;
	}
	if (Bone.Contains(TEXT("thigh")) || Bone.Contains(TEXT("calf")) || Bone.Contains(TEXT("foot"))
		|| Bone.Contains(TEXT("upperarm")) || Bone.Contains(TEXT("lowerarm")) || Bone.Contains(TEXT("hand"))
		|| Bone.Contains(TEXT("clavicle")))
	{
		return EDriftwakeHitZone::Limb;
	}
	return EDriftwakeHitZone::Chest;
}

float UDriftwakeCombatLibrary::ApplyZonedDamage(AActor* Target, float BaseDamage, EDriftwakeHitZone Zone, AActor* InstigatorActor)
{
	UAbilitySystemComponent* ASC = GetASC(Target);
	if (!ASC || !Target || !Target->HasAuthority())
	{
		return 0.f;
	}

	UDriftwakeAttributeSet* Attr = const_cast<UDriftwakeAttributeSet*>(ASC->GetSet<UDriftwakeAttributeSet>());
	if (!Attr)
	{
		return 0.f;
	}

	const float Damage = FMath::Max(0.f, BaseDamage * UDriftwakeDataCatalog::GetHitZoneMultiplier(Zone));
	float Remaining = Damage;

	const float Shield = Attr->GetShield();
	if (Shield > 0.f)
	{
		const float ShieldHit = FMath::Min(Shield, Remaining);
		Attr->SetShield(Shield - ShieldHit);
		Remaining -= ShieldHit;
	}

	if (Remaining > 0.f)
	{
		Attr->SetHealth(FMath::Max(0.f, Attr->GetHealth() - Remaining));
	}

	if (ADriftwakeCharacter* HitChar = Cast<ADriftwakeCharacter>(Target))
	{
		HitChar->NotifyHitReact(Damage);
	}

	return Damage;
}
