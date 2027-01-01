// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/SkyburnProtocolWeaponTypes.h"
#include "SkyburnProtocolWeaponComponent.generated.h"

class ASkyburnProtocolCharacter;

UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API USkyburnProtocolWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkyburnProtocolWeaponComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void RefreshFromInventory();
	bool TryFire();
	bool TryReload();
	bool TryUseConsumable();
	void AddReserveAmmo(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	int32 GetMagazineAmmo() const { return MagazineAmmo; }

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	int32 GetReserveAmmo() const { return ReserveAmmo; }

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool IsReloading() const { return bReloading; }

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool HasGun() const { return bHasGun; }

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	FName GetWeaponId() const { return WeaponId; }

	const FSkyburnProtocolWeaponStats& GetStats() const { return Stats; }

	FRotator ConsumeRecoil();

protected:
	void FinishReload();
	bool FireHitscan(const FVector& Start, const FVector& Dir);
	bool FireProjectile(const FVector& Start, const FVector& Dir);
	FVector ApplySpread(const FVector& Dir, bool bADS) const;
	void NotifyHit(AActor* Target, ESkyburnProtocolHitZone Zone, float Dealt);
	void ReportGunshot(const FVector& Location);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weapon")
	int32 MagazineAmmo = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weapon")
	int32 ReserveAmmo = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weapon")
	bool bReloading = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Weapon")
	bool bHasGun = false;

	FSkyburnProtocolWeaponStats Stats;
	float ReloadRemaining = 0.f;
	float LastFireTime = -100.f;
	FRotator PendingRecoil = FRotator::ZeroRotator;
	int32 ShotIndex = 0;
};
