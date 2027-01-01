// Copyright Driftwake. All Rights Reserved.

#include "Combat/DriftwakeWeaponComponent.h"
#include "Combat/DriftwakeWeaponCatalog.h"
#include "Combat/DriftwakeCombatLibrary.h"
#include "Combat/DriftwakeProjectile.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Characters/DriftwakeCharacter.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/DestructibleProp.h"
#include "Audio/DriftwakeAudioLibrary.h"
#include "VFX/DriftwakeFXLibrary.h"
#include "Perception/AISense_Hearing.h"
#include "Characters/AI/DriftwakeRaiderBrainComponent.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

UDriftwakeWeaponComponent::UDriftwakeWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UDriftwakeWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshFromInventory();
}

void UDriftwakeWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UDriftwakeWeaponComponent, WeaponId);
	DOREPLIFETIME(UDriftwakeWeaponComponent, MagazineAmmo);
	DOREPLIFETIME(UDriftwakeWeaponComponent, ReserveAmmo);
	DOREPLIFETIME(UDriftwakeWeaponComponent, bReloading);
	DOREPLIFETIME(UDriftwakeWeaponComponent, bHasGun);
}

void UDriftwakeWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bReloading)
	{
		ReloadRemaining -= DeltaTime;
		if (ReloadRemaining <= 0.f)
		{
			FinishReload();
		}
	}

	RefreshFromInventory();
}

void UDriftwakeWeaponComponent::RefreshFromInventory()
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	UInventoryComponent* Inv = Character->GetInventory();
	const FName Held = Inv ? Inv->GetVisibleHeldItemId() : NAME_None;
	bool bGunNow = false;
	if (!Held.IsNone())
	{
		if (UDriftwakeGameInstance* GI = Character->GetGameInstance<UDriftwakeGameInstance>())
		{
			if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
			{
				if (const FDriftwakeItemRow* Row = Catalog->FindItem(Held))
				{
					bGunNow = Row->Category == EDriftwakeItemCategory::Weapon;
				}
			}
		}
	}

	if (bGunNow && Held != WeaponId)
	{
		int32 GunsRank = 0;
		int32 ShipGuns = 0;
		if (ADriftwakePlayerState* PS = Character->GetPlayerState<ADriftwakePlayerState>())
		{
			GunsRank = PS->GetResearchRank(TEXT("guns"));
			ShipGuns = PS->GetResearchRank(TEXT("shipWeapons"));
		}
		WeaponId = Held;
		Stats = FDriftwakeWeaponCatalog::GetStats(WeaponId, GunsRank, ShipGuns);
		MagazineAmmo = Stats.MagazineSize;
		if (ReserveAmmo <= 0)
		{
			ReserveAmmo = Stats.MagazineSize * 2;
		}
		bHasGun = true;
		bReloading = false;
	}
	else if (!bGunNow)
	{
		bHasGun = false;
		WeaponId = NAME_None;
	}
	else
	{
		int32 GunsRank = 0;
		int32 ShipGuns = 0;
		if (ADriftwakePlayerState* PS = Character->GetPlayerState<ADriftwakePlayerState>())
		{
			GunsRank = PS->GetResearchRank(TEXT("guns"));
			ShipGuns = PS->GetResearchRank(TEXT("shipWeapons"));
		}
		Stats = FDriftwakeWeaponCatalog::GetStats(WeaponId, GunsRank, ShipGuns);
	}
}

void UDriftwakeWeaponComponent::AddReserveAmmo(int32 Amount)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReserveAmmo = FMath::Max(0, ReserveAmmo + Amount);
	}
}

FRotator UDriftwakeWeaponComponent::ConsumeRecoil()
{
	const FRotator Out = PendingRecoil;
	PendingRecoil = FRotator::ZeroRotator;
	return Out;
}

FVector UDriftwakeWeaponComponent::ApplySpread(const FVector& Dir, bool bADS) const
{
	const float Degrees = bADS ? Stats.ADSSpreadDegrees : Stats.HipSpreadDegrees;
	const float Cone = FMath::DegreesToRadians(Degrees);
	return FMath::VRandCone(Dir, Cone);
}

void UDriftwakeWeaponComponent::ReportGunshot(const FVector& Location)
{
	if (UWorld* World = GetWorld())
	{
		UAISense_Hearing::ReportNoiseEvent(World, Location, 1.f, GetOwner(), Stats.NoiseRange, TEXT("Gunshot"));

		TArray<AActor*> Raiders;
		UGameplayStatics::GetAllActorsOfClass(World, ARaiderCharacter::StaticClass(), Raiders);
		for (AActor* Actor : Raiders)
		{
			if (UDriftwakeRaiderBrainComponent* Brain = Actor->FindComponentByClass<UDriftwakeRaiderBrainComponent>())
			{
				if (FVector::Dist(Actor->GetActorLocation(), Location) <= Stats.NoiseRange)
				{
					Brain->HearGunshot(Location);
				}
			}
		}
	}
}

bool UDriftwakeWeaponComponent::TryReload()
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	if (!Character || !Character->HasAuthority() || !bHasGun || bReloading)
	{
		return false;
	}
	if (MagazineAmmo >= Stats.MagazineSize || ReserveAmmo <= 0)
	{
		return false;
	}

	bReloading = true;
	ReloadRemaining = DriftwakeConstants::ReloadSeconds;
	UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Reload, Character->GetActorLocation());
	return true;
}

void UDriftwakeWeaponComponent::FinishReload()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		bReloading = false;
		return;
	}

	const int32 Need = FMath::Max(0, Stats.MagazineSize - MagazineAmmo);
	const int32 Take = FMath::Min(Need, ReserveAmmo);
	MagazineAmmo += Take;
	ReserveAmmo -= Take;
	bReloading = false;
	ReloadRemaining = 0.f;
}

bool UDriftwakeWeaponComponent::TryUseConsumable()
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	if (!Character || !Character->HasAuthority())
	{
		return false;
	}

	UInventoryComponent* Inv = Character->GetInventory();
	if (!Inv)
	{
		return false;
	}

	const FName Held = Inv->GetVisibleHeldItemId();
	UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
	UDriftwakeAttributeSet* Attr = ASC ? const_cast<UDriftwakeAttributeSet*>(ASC->GetSet<UDriftwakeAttributeSet>()) : nullptr;
	if (!Attr)
	{
		return false;
	}

	if (Held == TEXT("medkit"))
	{
		if (!Inv->RemoveItem(TEXT("medkit"), 1))
		{
			return false;
		}
		Attr->SetHealth(FMath::Min(DriftwakeConstants::MaxHealth, Attr->GetHealth() + DriftwakeConstants::MedkitHeal));
		return true;
	}
	if (Held == TEXT("cell"))
	{
		if (!Inv->RemoveItem(TEXT("cell"), 1))
		{
			return false;
		}
		Attr->SetShield(FMath::Min(Attr->GetMaxShield(), Attr->GetShield() + DriftwakeConstants::ShieldCellRestore));
		return true;
	}
	if (Held == TEXT("ammo"))
	{
		if (!Inv->RemoveItem(TEXT("ammo"), 1))
		{
			return false;
		}
		AddReserveAmmo(DriftwakeConstants::AmmoPackReserve);
		return true;
	}
	return false;
}

bool UDriftwakeWeaponComponent::TryFire()
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	if (!Character || !Character->HasAuthority() || Character->IsDead())
	{
		return false;
	}

	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (GS && !GS->bCombatEnabled)
	{
		return false;
	}

	RefreshFromInventory();

	if (TryUseConsumable())
	{
		return true;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float Cooldown = bHasGun ? Stats.FireDelay : DriftwakeConstants::PunchCooldown;
	if (Now - LastFireTime < Cooldown || bReloading)
	{
		return false;
	}

	if (bHasGun)
	{
		if (MagazineAmmo <= 0)
		{
			TryReload();
			return false;
		}
		--MagazineAmmo;
	}

	LastFireTime = Now;
	++ShotIndex;

	FVector Start;
	FRotator Rot;
	Character->GetActorEyesViewPoint(Start, Rot);
	const FVector Dir = bHasGun ? ApplySpread(Rot.Vector(), Character->IsADS()) : Rot.Vector();

	if (bHasGun)
	{
		PendingRecoil.Pitch += Stats.RecoilPitch;
		PendingRecoil.Yaw += FMath::Sin(static_cast<float>(ShotIndex) * 1.7f) * Stats.RecoilYaw;
		ReportGunshot(Character->GetActorLocation());
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Fire, Character->GetActorLocation());
		UDriftwakeFXLibrary::SpawnFX(this, EDriftwakeFX::Muzzle, Start + Dir * 40.f, Dir.Rotation());
	}
	else
	{
		UDriftwakeAudioLibrary::PlayEvent(this, EDriftwakeAudioEvent::Hit, Character->GetActorLocation());
	}

	if (bHasGun && Stats.FireMode == EDriftwakeFireMode::Projectile)
	{
		return FireProjectile(Start, Dir);
	}
	return FireHitscan(Start, Dir);
}

bool UDriftwakeWeaponComponent::FireHitscan(const FVector& Start, const FVector& Dir)
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	const float Range = bHasGun ? Stats.Range : DriftwakeConstants::PunchReach;
	const float Damage = bHasGun ? Stats.Damage : DriftwakeConstants::PunchDamage;
	const FVector End = Start + Dir * Range;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftwakeFire), true, Character);
	Params.bReturnPhysicalMaterial = false;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return true;
	}

	AActor* Target = Hit.GetActor();
	if (!Target)
	{
		return true;
	}

	if (ADestructibleProp* Prop = Cast<ADestructibleProp>(Target))
	{
		Prop->TakeDamage(Damage, FDamageEvent(), Character->GetController(), Character);
	}

	const EDriftwakeHitZone Zone = UDriftwakeCombatLibrary::HitZoneFromHit(Hit);
	const float Dealt = UDriftwakeCombatLibrary::ApplyZonedDamage(Target, Damage, Zone, Character);
	if (Dealt > 0.f)
	{
		NotifyHit(Target, Zone, Dealt);
	}
	return true;
}

bool UDriftwakeWeaponComponent::FireProjectile(const FVector& Start, const FVector& Dir)
{
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Xform(Dir.Rotation(), Start + Dir * 50.f);
	if (ADriftwakeProjectile* Bolt = GetWorld()->SpawnActor<ADriftwakeProjectile>(ADriftwakeProjectile::StaticClass(), Xform, Params))
	{
		Bolt->InitShot(Character, Stats.Damage, Stats.ProjectileSpeed, 2.4f);
	}
	return true;
}

void UDriftwakeWeaponComponent::NotifyHit(AActor* Target, EDriftwakeHitZone Zone, float Dealt)
{
	(void)Dealt;
	ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	bool bKill = false;
	if (UAbilitySystemComponent* ASC = UDriftwakeCombatLibrary::GetASC(Target))
	{
		if (const UDriftwakeAttributeSet* Attr = ASC->GetSet<UDriftwakeAttributeSet>())
		{
			bKill = Attr->GetHealth() <= 0.f;
		}
	}
	if (const ARaiderCharacter* Raider = Cast<ARaiderCharacter>(Target))
	{
		bKill = bKill || Raider->IsEliminated() || Raider->IsDowned();
	}

	if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(Character->GetController()))
	{
		PC->ShowHitmarker(bKill, Zone == EDriftwakeHitZone::Head);
		if (bKill)
		{
			if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
			{
				Respawn->NotifyKill(PC);
			}
			if (ADriftwakePlayerState* PS = Character->GetPlayerState<ADriftwakePlayerState>())
			{
				PS->NotifyQuestKill();
			}
		}
	}
}
