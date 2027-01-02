// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolWeaponComponent.h"
#include "Combat/SkyburnProtocolWeaponCatalog.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Combat/SkyburnProtocolProjectile.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/DestructibleProp.h"
#include "Audio/SkyburnProtocolAudioLibrary.h"
#include "VFX/SkyburnProtocolFXLibrary.h"
#include "Perception/AISense_Hearing.h"
#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"

USkyburnProtocolWeaponComponent::USkyburnProtocolWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void USkyburnProtocolWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshFromInventory();
}

void USkyburnProtocolWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USkyburnProtocolWeaponComponent, WeaponId);
	DOREPLIFETIME(USkyburnProtocolWeaponComponent, MagazineAmmo);
	DOREPLIFETIME(USkyburnProtocolWeaponComponent, ReserveAmmo);
	DOREPLIFETIME(USkyburnProtocolWeaponComponent, bReloading);
	DOREPLIFETIME(USkyburnProtocolWeaponComponent, bHasGun);
}

void USkyburnProtocolWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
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

void USkyburnProtocolWeaponComponent::RefreshFromInventory()
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	UInventoryComponent* Inv = Character->GetInventory();
	const FName Held = Inv ? Inv->GetVisibleHeldItemId() : NAME_None;
	bool bGunNow = false;
	if (!Held.IsNone())
	{
		if (USkyburnProtocolGameInstance* GI = Character->GetGameInstance<USkyburnProtocolGameInstance>())
		{
			if (USkyburnProtocolDataCatalog* Catalog = GI->GetCatalog())
			{
				if (const FSkyburnProtocolItemRow* Row = Catalog->FindItem(Held))
				{
					bGunNow = Row->Category == ESkyburnProtocolItemCategory::Weapon;
				}
			}
		}
	}

	if (bGunNow && Held != WeaponId)
	{
		int32 GunsRank = 0;
		int32 ShipGuns = 0;
		if (ASkyburnProtocolPlayerState* PS = Character->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			GunsRank = PS->GetResearchRank(TEXT("guns"));
			ShipGuns = PS->GetResearchRank(TEXT("shipWeapons"));
		}
		WeaponId = Held;
		Stats = FSkyburnProtocolWeaponCatalog::GetStats(WeaponId, GunsRank, ShipGuns);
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
		if (ASkyburnProtocolPlayerState* PS = Character->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			GunsRank = PS->GetResearchRank(TEXT("guns"));
			ShipGuns = PS->GetResearchRank(TEXT("shipWeapons"));
		}
		Stats = FSkyburnProtocolWeaponCatalog::GetStats(WeaponId, GunsRank, ShipGuns);
	}
}

void USkyburnProtocolWeaponComponent::AddReserveAmmo(int32 Amount)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReserveAmmo = FMath::Max(0, ReserveAmmo + Amount);
	}
}

FRotator USkyburnProtocolWeaponComponent::ConsumeRecoil()
{
	const FRotator Out = PendingRecoil;
	PendingRecoil = FRotator::ZeroRotator;
	return Out;
}

FVector USkyburnProtocolWeaponComponent::ApplySpread(const FVector& Dir, bool bADS) const
{
	const float Degrees = bADS ? Stats.ADSSpreadDegrees : Stats.HipSpreadDegrees;
	const float Cone = FMath::DegreesToRadians(Degrees);
	return FMath::VRandCone(Dir, Cone);
}

void USkyburnProtocolWeaponComponent::ReportGunshot(const FVector& Location)
{
	if (UWorld* World = GetWorld())
	{
		UAISense_Hearing::ReportNoiseEvent(World, Location, 1.f, GetOwner(), Stats.NoiseRange, TEXT("Gunshot"));

		TArray<AActor*> Raiders;
		UGameplayStatics::GetAllActorsOfClass(World, ARaiderCharacter::StaticClass(), Raiders);
		for (AActor* Actor : Raiders)
		{
			if (USkyburnProtocolRaiderBrainComponent* Brain = Actor->FindComponentByClass<USkyburnProtocolRaiderBrainComponent>())
			{
				if (FVector::Dist(Actor->GetActorLocation(), Location) <= Stats.NoiseRange)
				{
					Brain->HearGunshot(Location);
				}
			}
		}
	}
}

bool USkyburnProtocolWeaponComponent::TryReload()
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	if (!Character || !Character->HasAuthority() || !bHasGun || bReloading)
	{
		return false;
	}
	if (MagazineAmmo >= Stats.MagazineSize || ReserveAmmo <= 0)
	{
		return false;
	}

	bReloading = true;
	ReloadRemaining = SkyburnProtocolConstants::ReloadSeconds;
	USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Reload, Character->GetActorLocation());
	return true;
}

void USkyburnProtocolWeaponComponent::FinishReload()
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

bool USkyburnProtocolWeaponComponent::TryUseConsumable()
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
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
	USkyburnProtocolAttributeSet* Attr = ASC ? const_cast<USkyburnProtocolAttributeSet*>(ASC->GetSet<USkyburnProtocolAttributeSet>()) : nullptr;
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
		Attr->SetHealth(FMath::Min(SkyburnProtocolConstants::MaxHealth, Attr->GetHealth() + SkyburnProtocolConstants::MedkitHeal));
		return true;
	}
	if (Held == TEXT("plate") || Held == TEXT("cell"))
	{
		// Plates repair through the 1.5 s use action, not an instant click.
		return true;
	}
	if (Held == TEXT("ammo"))
	{
		if (!Inv->RemoveItem(TEXT("ammo"), 1))
		{
			return false;
		}
		AddReserveAmmo(SkyburnProtocolConstants::AmmoPackReserve);
		return true;
	}
	return false;
}

bool USkyburnProtocolWeaponComponent::TryFire()
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	if (!Character || !Character->HasAuthority() || Character->IsDead())
	{
		return false;
	}

	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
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
	const float Cooldown = bHasGun ? Stats.FireDelay : SkyburnProtocolConstants::PunchCooldown;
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
	const FVector EyeStart = Start;
	if (bHasGun)
	{
		Start = Character->GetWeaponMuzzleLocation();
	}
	// Trace from the center of the active camera, then send the shot from the muzzle to that point.
	if (Character->IsLocallyControlled())
	{
		const APlayerController* PC = Cast<APlayerController>(Character->GetController());
		const UCameraComponent* AimCamera = nullptr;
		if (Character->GetFirstPersonCamera() && Character->GetFirstPersonCamera()->IsActive())
		{
			AimCamera = Character->GetFirstPersonCamera();
		}
		else
		{
			AimCamera = Character->GetFollowCamera();
		}
		if (AimCamera || (PC && PC->PlayerCameraManager))
		{
			const FVector CamLoc = AimCamera ? AimCamera->GetComponentLocation() : PC->PlayerCameraManager->GetCameraLocation();
			const FVector CamDir = AimCamera ? AimCamera->GetForwardVector() : PC->PlayerCameraManager->GetCameraRotation().Vector();
			const float AimRange = bHasGun ? Stats.Range : SkyburnProtocolConstants::PunchReach;
			FVector AimPoint = CamLoc + CamDir * FMath::Max(AimRange, 10000.f);
			FHitResult AimHit;
			FCollisionQueryParams AimParams(SCENE_QUERY_STAT(SkyburnProtocolCrosshairAim), true, Character);
			TArray<AActor*> Attached;
			Character->GetAttachedActors(Attached, true, true);
			AimParams.AddIgnoredActors(Attached);
			if (GetWorld()->LineTraceSingleByChannel(AimHit, CamLoc, AimPoint, ECC_Visibility, AimParams))
			{
				AimPoint = AimHit.ImpactPoint;
			}
			const FVector ToAim = AimPoint - Start;
			if (ToAim.SizeSquared() > 1.f && FVector::DotProduct(ToAim, CamDir) > 0.f)
			{
				Rot = ToAim.Rotation();
			}
			else if (bHasGun)
			{
				Rot = CamDir.Rotation();
			}
			UE_LOG(LogTemp, Verbose, TEXT("CROSSHAIR fire camera=%s target=%s muzzle=%s dir=%s"), *CamLoc.ToCompactString(), *AimPoint.ToCompactString(), *Start.ToCompactString(), *Rot.Vector().ToCompactString());
		}
	}
	const FVector Dir = bHasGun ? ApplySpread(Rot.Vector(), Character->IsADS()) : Rot.Vector();
	if (bHasGun)
	{
		FHitResult CoverHit;
		FCollisionQueryParams CoverParams(SCENE_QUERY_STAT(SkyburnProtocolMuzzleCover), true, Character);
		TArray<AActor*> Attached;
		Character->GetAttachedActors(Attached, true, true);
		CoverParams.AddIgnoredActors(Attached);
		if (GetWorld()->LineTraceSingleByChannel(CoverHit, EyeStart, Start, ECC_Visibility, CoverParams))
		{
			// The barrel is inside cover: keep the shot on the player's side of it.
			Start = EyeStart;
		}
	}

	if (bHasGun)
	{
		PendingRecoil.Pitch += Stats.RecoilPitch;
		PendingRecoil.Yaw += FMath::Sin(static_cast<float>(ShotIndex) * 1.7f) * Stats.RecoilYaw;
		ReportGunshot(Character->GetActorLocation());
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Fire, Character->GetActorLocation());
		USkyburnProtocolFXLibrary::SpawnFX(this, ESkyburnProtocolFX::Muzzle, Start, Dir.Rotation());
	}
	else
	{
		USkyburnProtocolAudioLibrary::PlayEvent(this, ESkyburnProtocolAudioEvent::Hit, Character->GetActorLocation());
	}

	if (bHasGun && Stats.FireMode == ESkyburnProtocolFireMode::Projectile)
	{
		return FireProjectile(Start, Dir);
	}
	return FireHitscan(Start, Dir);
}

bool USkyburnProtocolWeaponComponent::FireHitscan(const FVector& Start, const FVector& Dir)
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	const float Range = bHasGun ? Stats.Range : SkyburnProtocolConstants::PunchReach;
	const float Damage = bHasGun ? Stats.Damage : SkyburnProtocolConstants::PunchDamage;
	const FVector End = Start + Dir * Range;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnProtocolFire), true, Character);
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

	const ESkyburnProtocolHitZone Zone = USkyburnProtocolCombatLibrary::HitZoneFromHit(Hit);
	const float Dealt = USkyburnProtocolCombatLibrary::ApplyZonedDamage(Target, Damage, Zone, Character);
	if (Dealt > 0.f)
	{
		NotifyHit(Target, Zone, Dealt);
	}
	return true;
}

bool USkyburnProtocolWeaponComponent::FireProjectile(const FVector& Start, const FVector& Dir)
{
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.Instigator = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Xform(Dir.Rotation(), bHasGun ? Start : Start + Dir * 50.f);
	if (ASkyburnProtocolProjectile* Bolt = GetWorld()->SpawnActor<ASkyburnProtocolProjectile>(ASkyburnProtocolProjectile::StaticClass(), Xform, Params))
	{
		Bolt->InitShot(Character, Stats.Damage, Stats.ProjectileSpeed, 2.4f);
	}
	return true;
}

void USkyburnProtocolWeaponComponent::NotifyHit(AActor* Target, ESkyburnProtocolHitZone Zone, float Dealt)
{
	(void)Dealt;
	ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	bool bKill = false;
	if (UAbilitySystemComponent* ASC = USkyburnProtocolCombatLibrary::GetASC(Target))
	{
		if (const USkyburnProtocolAttributeSet* Attr = ASC->GetSet<USkyburnProtocolAttributeSet>())
		{
			bKill = Attr->GetHealth() <= 0.f;
		}
	}
	if (const ARaiderCharacter* Raider = Cast<ARaiderCharacter>(Target))
	{
		bKill = bKill || Raider->IsEliminated() || Raider->IsDowned();
	}

	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(Character->GetController()))
	{
		PC->ShowHitmarker(bKill, Zone == ESkyburnProtocolHitZone::Head);
		if (bKill)
		{
			if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
			{
				Respawn->NotifyKill(PC);
			}
			if (ASkyburnProtocolPlayerState* PS = Character->GetPlayerState<ASkyburnProtocolPlayerState>())
			{
				PS->NotifyQuestKill();
			}
		}
	}
}
