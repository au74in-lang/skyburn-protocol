// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SkyburnProtocolTypes.generated.h"

UENUM(BlueprintType)
enum class ESkyburnProtocolPlanet : uint8
{
	Haven		UMETA(DisplayName = "Haven"),
	Homestead	UMETA(DisplayName = "Homestead"),
	Ashwake		UMETA(DisplayName = "Ashwake")
};

/** Raid loot rarity. Six tiers. Hidden until a crate, bag, or drop is opened. */
UENUM(BlueprintType)
enum class ESkyburnProtocolRaidRarity : uint8
{
	Common		UMETA(DisplayName = "Common"),
	Uncommon	UMETA(DisplayName = "Uncommon"),
	Rare		UMETA(DisplayName = "Rare"),
	Epic		UMETA(DisplayName = "Epic"),
	Legendary	UMETA(DisplayName = "Legendary"),
	Secret		UMETA(DisplayName = "Secret")
};

/** Progression gear, bases, and ships. Four tiers. Never shown on other players. */
UENUM(BlueprintType)
enum class ESkyburnProtocolProgressionTier : uint8
{
	Common		UMETA(DisplayName = "Common"),
	Uncommon	UMETA(DisplayName = "Uncommon"),
	Epic		UMETA(DisplayName = "Epic"),
	Legendary	UMETA(DisplayName = "Legendary")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolHitZone : uint8
{
	Head	UMETA(DisplayName = "Head"),
	Chest	UMETA(DisplayName = "Chest"),
	Limb	UMETA(DisplayName = "Limb")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolShipId : uint8
{
	LoanSkiff	UMETA(DisplayName = "Loan Skiff"),
	Needlewake	UMETA(DisplayName = "Needlewake"),
	Keelrunner	UMETA(DisplayName = "Keelrunner"),
	Holdfast	UMETA(DisplayName = "Holdfast")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolHomeTier : uint8
{
	None	UMETA(DisplayName = "None"),
	T1		UMETA(DisplayName = "T1 Surface Home"),
	T2		UMETA(DisplayName = "T2 Larger Home"),
	T3		UMETA(DisplayName = "T3 Orbital Station"),
	T4		UMETA(DisplayName = "T4 Converted Ship Station")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolItemCategory : uint8
{
	Weapon		UMETA(DisplayName = "Weapon"),
	Armor		UMETA(DisplayName = "Armor"),
	Shield		UMETA(DisplayName = "Shield"),
	Consumable	UMETA(DisplayName = "Consumable"),
	Ammo		UMETA(DisplayName = "Ammo"),
	Material	UMETA(DisplayName = "Material"),
	Cosmetic	UMETA(DisplayName = "Cosmetic"),
	Quest		UMETA(DisplayName = "Quest"),
	ShipPart	UMETA(DisplayName = "Ship Part"),
	Rig			UMETA(DisplayName = "Rig"),
	Backpack	UMETA(DisplayName = "Backpack"),
	Helmet		UMETA(DisplayName = "Helmet"),
	Melee		UMETA(DisplayName = "Melee"),
	Gadget		UMETA(DisplayName = "Gadget"),
	Currency	UMETA(DisplayName = "Currency")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolRespawnChoice : uint8
{
	Haven	UMETA(DisplayName = "Haven"),
	Home	UMETA(DisplayName = "Home")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolCasinoGame : uint8
{
	Roulette	UMETA(DisplayName = "Roulette"),
	Slots		UMETA(DisplayName = "Slots"),
	Blackjack	UMETA(DisplayName = "Blackjack"),
	Dice		UMETA(DisplayName = "Dice")
};

UENUM(BlueprintType)
enum class ESkyburnProtocolHeadBob : uint8
{
	None	UMETA(DisplayName = "None"),
	Low		UMETA(DisplayName = "Low"),
	Full	UMETA(DisplayName = "Full")
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Quantity = 0;

	/** Raid rarity. Only meaningful after the container is opened. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	ESkyburnProtocolRaidRarity RaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	ESkyburnProtocolProgressionTier ProgressionTier = ESkyburnProtocolProgressionTier::Common;

	bool IsValid() const { return !ItemId.IsNone() && Quantity > 0; }
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolItemCategory Category = ESkyburnProtocolItemCategory::Material;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolRaidRarity DefaultRaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ESkyburnProtocolProgressionTier ProgressionTier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MaxStack = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 VendorValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	float Damage = 0.f;

	/** Shield items grant this many bars (0-4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ShieldBars = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bRaidLoot = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 MagazineSize = 0;

	/** Armor kit tier. Rare kits still grant the Uncommon shield tier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 ArmorTier = 0;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolShipRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	ESkyburnProtocolProgressionTier Tier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float MaxSpeed = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Acceleration = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Handling = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Hull = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	int32 CargoSlots = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	bool bHasWeapons = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float WeaponDamage = 0.f;

	/** Seconds to finish engine startup. Faster on higher ship tiers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float EngineStartupSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float Shield = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ship")
	float BoostSpeed = 100.f;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolRarityRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	ESkyburnProtocolRaidRarity RaidRarity = ESkyburnProtocolRaidRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	float DropWeight = 1.f;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolTierRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tier")
	ESkyburnProtocolProgressionTier Tier = ESkyburnProtocolProgressionTier::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tier")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tier")
	int32 Rank = 0;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolPlanetInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	FText Summary;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	FName MapName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	bool bSafeZone = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet")
	bool bRaidInstance = false;
};

namespace SkyburnProtocolConstants
{
	constexpr float MaxHealth = 100.f;
	constexpr int32 MaxShieldBars = 4;
	constexpr float HeadDamageMultiplier = 2.0f;
	constexpr float ChestDamageMultiplier = 1.0f;
	constexpr float LimbDamageMultiplier = 0.6f;
	constexpr float HelmetHeadshotScale = 0.85f;
	constexpr float LootBagDespawnSeconds = 330.f;
	constexpr float RespawnBaseSeconds = 15.f;
	constexpr float RespawnSecondsPerDeath = 10.f;
	constexpr float RespawnResetIdleSeconds = 300.f;
	constexpr float AtmosphereExitHoldSeconds = 2.8f;
	constexpr float AtmosphereCeiling = 78.f;
	constexpr float ZoneRadius = 132.f;
	constexpr float LeaveMargin = 36.f;
	constexpr float VaultHackSeconds = 3.4f;
	constexpr float VaultAlarmCountdownSeconds = 8.0f;
	constexpr float RaidClockSeconds = 360.f;
	constexpr int32 HotbarSize = 6;
	constexpr int32 WeaponHotbarSlots = 2;
	constexpr int32 MaxGearHotbarSlots = 4;
	constexpr int32 BackpackSize = 20;
	constexpr int32 ShipHoldCapacity = 4;
	constexpr int32 StartingScrip = 0;
	constexpr float CharacterCapsuleRadius = 42.f;
	constexpr float CharacterCapsuleHalfHeight = 89.f;
	constexpr float DefaultCameraFOV = 110.f; // on-foot FOV 110 for both presets
constexpr float ClassicCameraFOV = 110.f;
	constexpr float ADSCameraFOV = 90.f;
	constexpr float MinCameraFOV = 70.f;
	constexpr float MaxCameraFOV = 110.f;
	constexpr float WalkSpeed = 330.f; // W/ASD = brisk walk / light jog
	constexpr float SprintSpeed = 600.f; // Shift, forward only
	constexpr float AimSpeed = 330.f; // ADS forces walk speed
	constexpr float CrouchSpeed = 220.f; // crouch move: long low strides // slower than walk
	constexpr float JumpVelocity = 740.f;
	constexpr float GravityZ = -2200.f;
	constexpr float PunchDamage = 8.f;
	constexpr float PunchCooldown = 0.45f;
	constexpr float PunchReach = 220.f;
	constexpr float ReloadSeconds = 1.15f;
	constexpr float HitStopHitSeconds = 0.045f;
	constexpr float HitStopKillSeconds = 0.08f;
	constexpr float ShieldPerBar = 25.f;
	constexpr float MedkitHeal = 40.f;
	constexpr float PlateUseSeconds = 1.5f;
	constexpr int32 PlateMaxStack = 5;
	constexpr int32 AmmoPackReserve = 16;
	constexpr float CrouchBlendSeconds = 0.2f;
	constexpr float CrouchPelvisDropCm = 40.f;
}
