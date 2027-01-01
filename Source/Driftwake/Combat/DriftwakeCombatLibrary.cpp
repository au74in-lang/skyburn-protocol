// Copyright Driftwake. All Rights Reserved.

#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Combat/DriftwakeHitboxComponent.h"
#include "Core/DriftwakeDataCatalog.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"
#include "Characters/DriftwakeCharacter.h"
#include "Framework/DriftwakePlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Framework/DriftwakeGameState.h"
#include "Engine/World.h"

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

EDriftwakeHitZone UDriftwakeCombatLibrary::HitZoneFromHit(const FHitResult& Hit)
{
	if (Hit.GetComponent() && (Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Head"))
		|| Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Chest"))
		|| Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Limb"))))
	{
		return UDriftwakeHitboxComponent::ZoneFromHit(Hit);
	}
	return HitZoneFromBone(Hit.BoneName);
}

bool UDriftwakeCombatLibrary::TargetHasHelmet(AActor* Target)
{
	const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Target);
	if (!Character)
	{
		return false;
	}
	if (const ADriftwakePlayerState* PS = Character->GetPlayerState<ADriftwakePlayerState>())
	{
		return PS->HasHelmetEquipped();
	}
	return false;
}

float UDriftwakeCombatLibrary::ApplyZonedDamage(AActor* Target, float BaseDamage, EDriftwakeHitZone Zone, AActor* InstigatorActor)
{
	UAbilitySystemComponent* ASC = GetASC(Target);
	if (!ASC || !Target || !Target->HasAuthority())
	{
		return 0.f;
	}

	if (const UWorld* World = Target->GetWorld())
	{
		if (const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>())
		{
			if (GS->bSafeZone || !GS->bCombatEnabled)
			{
				return 0.f;
			}
		}
	}

	UDriftwakeAttributeSet* Attr = const_cast<UDriftwakeAttributeSet*>(ASC->GetSet<UDriftwakeAttributeSet>());
	if (!Attr)
	{
		return 0.f;
	}

	if (ARaiderCharacter* Raider = Cast<ARaiderCharacter>(Target))
	{
		if (Raider->IsEliminated())
		{
			return 0.f;
		}
		if (Raider->IsDowned())
		{
			Raider->SetActorHiddenInGame(true);
			Raider->SetActorEnableCollision(false);
			Raider->SetLifeSpan(2.f);
			if (ADriftwakeCharacter* Killer = Cast<ADriftwakeCharacter>(InstigatorActor))
			{
				Killer->NotifyHitReact(0.f);
			}
			return FMath::Max(1.f, BaseDamage);
		}
	}

	float Damage = FMath::Max(0.f, BaseDamage * UDriftwakeDataCatalog::GetHitZoneMultiplier(Zone));
	if (Zone == EDriftwakeHitZone::Head && TargetHasHelmet(Target))
	{
		Damage *= DriftwakeConstants::HelmetHeadshotScale;
	}

	float Remaining = Damage;
	const float Shield = Attr->GetShield();
	if (Shield > 0.f)
	{
		const float ShieldHit = FMath::Min(Shield, Remaining);
		Attr->SetShield(Shield - ShieldHit);
		Remaining -= ShieldHit;
		const float WearAdd = ShieldHit * 0.22f;
		Attr->SetShieldWear(FMath::Min(Attr->GetMaxShield() * 0.55f, Attr->GetShieldWear() + WearAdd));
	}

	if (Remaining > 0.f)
	{
		Attr->SetHealth(FMath::Max(0.f, Attr->GetHealth() - Remaining));
	}

	const float Now = Target->GetWorld() ? Target->GetWorld()->GetTimeSeconds() : 0.f;
	Attr->NotifyDamaged(Now);

	if (ADriftwakeCharacter* HitChar = Cast<ADriftwakeCharacter>(Target))
	{
		HitChar->NotifyHitReact(Damage);
	}

	return Damage;
}
