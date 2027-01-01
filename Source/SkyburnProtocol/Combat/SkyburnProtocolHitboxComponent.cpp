// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolHitboxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Character.h"
#include "Core/SkyburnProtocolTypes.h"

USkyburnProtocolHitboxComponent::USkyburnProtocolHitboxComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USkyburnProtocolHitboxComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildHitboxes();
}

USphereComponent* USkyburnProtocolHitboxComponent::MakeSphere(const FName& Name, float Radius, const FVector& Rel)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	USphereComponent* Sphere = NewObject<USphereComponent>(Owner, Name);
	Sphere->SetupAttachment(Owner->GetRootComponent());
	Sphere->InitSphereRadius(Radius);
	Sphere->SetRelativeLocation(Rel);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_Pawn);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Sphere->SetGenerateOverlapEvents(false);
	Sphere->SetCanEverAffectNavigation(false);
	Sphere->ComponentTags.Add(Name);
	Sphere->RegisterComponent();
	Owner->AddInstanceComponent(Sphere);
	return Sphere;
}

UCapsuleComponent* USkyburnProtocolHitboxComponent::MakeCapsule(const FName& Name, float Radius, float HalfHeight, const FVector& Rel)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	UCapsuleComponent* Capsule = NewObject<UCapsuleComponent>(Owner, Name);
	Capsule->SetupAttachment(Owner->GetRootComponent());
	Capsule->InitCapsuleSize(Radius, HalfHeight);
	Capsule->SetRelativeLocation(Rel);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionObjectType(ECC_Pawn);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Capsule->SetGenerateOverlapEvents(false);
	Capsule->SetCanEverAffectNavigation(false);
	Capsule->ComponentTags.Add(Name);
	Capsule->RegisterComponent();
	Owner->AddInstanceComponent(Capsule);
	return Capsule;
}

void USkyburnProtocolHitboxComponent::BuildHitboxes()
{
	if (Head)
	{
		return;
	}

	const float Half = SkyburnProtocolConstants::CharacterCapsuleHalfHeight;
	// Blueprint metres: height 1.78, head at height-0.16. Unreal centimetres, origin at capsule centre.
	Head = MakeSphere(TEXT("HitZone.Head"), 16.f, FVector(0.f, 0.f, Half - 16.f));
	Torso = MakeCapsule(TEXT("HitZone.Chest"), 25.f, 24.f, FVector(0.f, 0.f, 27.f));

	Limbs.Add(MakeCapsule(TEXT("HitZone.Limb"), 10.f, 28.f, FVector(0.f, 22.f, 18.f)));
	Limbs.Add(MakeCapsule(TEXT("HitZone.Limb"), 10.f, 28.f, FVector(0.f, -22.f, 18.f)));
	Limbs.Add(MakeCapsule(TEXT("HitZone.Limb"), 11.f, 36.f, FVector(0.f, 12.f, -Half + 40.f)));
	Limbs.Add(MakeCapsule(TEXT("HitZone.Limb"), 11.f, 36.f, FVector(0.f, -12.f, -Half + 40.f)));
}

ESkyburnProtocolHitZone USkyburnProtocolHitboxComponent::ZoneFromComponent(const UPrimitiveComponent* Component) const
{
	if (!Component)
	{
		return ESkyburnProtocolHitZone::Chest;
	}
	if (Component == Head || Component->ComponentHasTag(TEXT("HitZone.Head")))
	{
		return ESkyburnProtocolHitZone::Head;
	}
	if (Component->ComponentHasTag(TEXT("HitZone.Limb")))
	{
		return ESkyburnProtocolHitZone::Limb;
	}
	return ESkyburnProtocolHitZone::Chest;
}

ESkyburnProtocolHitZone USkyburnProtocolHitboxComponent::ZoneFromHit(const FHitResult& Hit)
{
	if (const UPrimitiveComponent* Comp = Hit.GetComponent())
	{
		if (Comp->ComponentHasTag(TEXT("HitZone.Head")))
		{
			return ESkyburnProtocolHitZone::Head;
		}
		if (Comp->ComponentHasTag(TEXT("HitZone.Limb")))
		{
			return ESkyburnProtocolHitZone::Limb;
		}
		if (Comp->ComponentHasTag(TEXT("HitZone.Chest")))
		{
			return ESkyburnProtocolHitZone::Chest;
		}
	}
	return ESkyburnProtocolHitZone::Chest;
}
