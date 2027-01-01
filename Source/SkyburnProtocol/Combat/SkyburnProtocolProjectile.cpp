// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolProjectile.h"
#include "Combat/SkyburnProtocolCombatLibrary.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "World/DestructibleProp.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"

ASkyburnProtocolProjectile::ASkyburnProtocolProjectile()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(6.f);
	Collision->SetCollisionProfileName(TEXT("Projectile"));
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Collision->SetNotifyRigidBodyCollision(true);
	SetRootComponent(Collision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 18000.f;
	Movement->MaxSpeed = 24000.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->ProjectileGravityScale = 0.08f;
	Movement->bShouldBounce = false;

	InitialLifeSpan = 2.4f;
}

void ASkyburnProtocolProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (Collision)
	{
		Collision->OnComponentHit.AddDynamic(this, &ASkyburnProtocolProjectile::OnHit);
		if (AActor* Inst = ShotInstigator.Get())
		{
			Collision->IgnoreActorWhenMoving(Inst, true);
		}
	}
}

void ASkyburnProtocolProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASkyburnProtocolProjectile, Damage);
}

void ASkyburnProtocolProjectile::InitShot(AActor* InInstigatorActor, float InDamage, float Speed, float LifeSeconds)
{
	ShotInstigator = InInstigatorActor;
	Damage = InDamage;
	SetInstigator(Cast<APawn>(InInstigatorActor));
	SetOwner(InInstigatorActor);
	if (Movement)
	{
		Movement->InitialSpeed = Speed;
		Movement->MaxSpeed = Speed;
		Movement->Velocity = GetActorForwardVector() * Speed;
	}
	InitialLifeSpan = LifeSeconds;
	if (Collision && InInstigatorActor)
	{
		Collision->IgnoreActorWhenMoving(InInstigatorActor, true);
	}
}

void ASkyburnProtocolProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	(void)HitComp;
	(void)OtherComp;
	(void)NormalImpulse;

	if (!HasAuthority() || !OtherActor || OtherActor == ShotInstigator.Get())
	{
		return;
	}

	if (ADestructibleProp* Prop = Cast<ADestructibleProp>(OtherActor))
	{
		Prop->TakeDamage(Damage, FDamageEvent(), GetInstigatorController(), this);
	}

	const ESkyburnProtocolHitZone Zone = USkyburnProtocolCombatLibrary::HitZoneFromHit(Hit);
	USkyburnProtocolCombatLibrary::ApplyZonedDamage(OtherActor, Damage, Zone, ShotInstigator.Get());
	Destroy();
}
