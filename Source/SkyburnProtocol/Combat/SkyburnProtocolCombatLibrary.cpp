// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Combat/SkyburnProtocolHitboxComponent.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Engine/World.h"

UAbilitySystemComponent* USkyburnProtocolCombatLibrary::GetASC(AActor* Actor)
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

ESkyburnProtocolHitZone USkyburnProtocolCombatLibrary::HitZoneFromBone(FName BoneName)
{
	const FString Bone = BoneName.ToString().ToLower();
	if (Bone.Contains(TEXT("head")) || Bone.Contains(TEXT("neck")))
	{
		return ESkyburnProtocolHitZone::Head;
	}
	if (Bone.Contains(TEXT("thigh")) || Bone.Contains(TEXT("calf")) || Bone.Contains(TEXT("foot"))
		|| Bone.Contains(TEXT("upperarm")) || Bone.Contains(TEXT("lowerarm")) || Bone.Contains(TEXT("hand"))
		|| Bone.Contains(TEXT("clavicle")))
	{
		return ESkyburnProtocolHitZone::Limb;
	}
	return ESkyburnProtocolHitZone::Chest;
}

ESkyburnProtocolHitZone USkyburnProtocolCombatLibrary::HitZoneFromHit(const FHitResult& Hit)
{
	if (Hit.GetComponent() && (Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Head"))
		|| Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Chest"))
		|| Hit.GetComponent()->ComponentHasTag(TEXT("HitZone.Limb"))))
	{
		return USkyburnProtocolHitboxComponent::ZoneFromHit(Hit);
	}
	return HitZoneFromBone(Hit.BoneName);
}

bool USkyburnProtocolCombatLibrary::TargetHasHelmet(AActor* Target)
{
	const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Target);
	if (!Character)
	{
		return false;
	}
	if (const ASkyburnProtocolPlayerState* PS = Character->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		return PS->HasHelmetEquipped();
	}
	return false;
}

namespace
{
	const TCHAR* ZoneToken(ESkyburnProtocolHitZone Zone)
	{
		switch (Zone)
		{
		case ESkyburnProtocolHitZone::Head: return TEXT("head");
		case ESkyburnProtocolHitZone::Limb: return TEXT("limb");
		case ESkyburnProtocolHitZone::Chest:
		default: return TEXT("chest");
		}
	}
}

float USkyburnProtocolCombatLibrary::ApplyZonedDamage(AActor* Target, float BaseDamage, ESkyburnProtocolHitZone Zone, AActor* InstigatorActor)
{
	if (!Target)
	{
		return 0.f;
	}
	if (const UWorld* World = Target->GetWorld())
	{
		if (const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
		{
			if (GS->bSafeZone || !GS->bCombatEnabled)
			{
				return 0.f;
			}
		}
	}
	return ApplyZonedDamageForced(Target, BaseDamage, Zone, InstigatorActor);
}

float USkyburnProtocolCombatLibrary::ApplyZonedDamageForced(AActor* Target, float BaseDamage, ESkyburnProtocolHitZone Zone, AActor* InstigatorActor)
{
	UAbilitySystemComponent* ASC = GetASC(Target);
	if (!ASC || !Target || !Target->HasAuthority())
	{
		return 0.f;
	}

	USkyburnProtocolAttributeSet* Attr = const_cast<USkyburnProtocolAttributeSet*>(ASC->GetSet<USkyburnProtocolAttributeSet>());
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
			if (ASkyburnProtocolCharacter* Killer = Cast<ASkyburnProtocolCharacter>(InstigatorActor))
			{
				Killer->NotifyHitReact(0.f);
			}
			return FMath::Max(1.f, BaseDamage);
		}
	}

	float Damage = FMath::Max(0.f, BaseDamage * USkyburnProtocolDataCatalog::GetHitZoneMultiplier(Zone));
	if (Zone == ESkyburnProtocolHitZone::Head && TargetHasHelmet(Target))
	{
		Damage *= SkyburnProtocolConstants::HelmetHeadshotScale;
	}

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

	Attr->LastDamageWorldTime = Target->GetWorld() ? Target->GetWorld()->GetTimeSeconds() : 0.f;

	UE_LOG(LogTemp, Log, TEXT("ARMORHIT zone=%s dmg=%.1f shield=%.1f hp=%.1f"),
		ZoneToken(Zone), Damage, Attr->GetShield(), Attr->GetHealth());

	if (ASkyburnProtocolCharacter* HitChar = Cast<ASkyburnProtocolCharacter>(Target))
	{
		HitChar->NotifyHitReact(Damage);
	}

	return Damage;
}
