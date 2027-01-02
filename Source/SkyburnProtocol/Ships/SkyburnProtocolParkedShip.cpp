// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolParkedShip.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectGlobals.h"
#include "Ships/SkyburnProtocolShipVisual.h"
#include "Ships/SkyburnProtocolC2Gear.h"
#include "Components/PointLightComponent.h"

ASkyburnProtocolParkedShip::ASkyburnProtocolParkedShip()
{
	PrimaryActorTick.bCanEverTick = false;
	Hull = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hull"));
	SetRootComponent(Hull);
	Canopy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Canopy"));
	Canopy->SetupAttachment(Hull);
	EngineL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EngineL"));
	EngineL->SetupAttachment(Hull);
	EngineR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EngineR"));
	EngineR->SetupAttachment(Hull);
	Gear = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gear"));
	Gear->SetupAttachment(Hull);
}

UStaticMesh* ASkyburnProtocolParkedShip::LoadShipPart(const TCHAR* Token)
{
	const FString Names[] = {
		FString::Printf(TEXT("SM_LoanSkiff_%s_LOD0"), Token),
		FString::Printf(TEXT("SM_LoanSkiff_%s"), Token),
	};
	for (const FString& Name : Names)
	{
		const FString Path = FString::Printf(TEXT("/Game/Models/Ships/%s.%s"), *Name, *Name);
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet)))
		{
			return Mesh;
		}
	}
	return nullptr;
}

void ASkyburnProtocolParkedShip::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* SingleSkiff = SkyburnC2Gear::LoadHull())
	{
		Hull->SetStaticMesh(SingleSkiff);
		SkyburnC2Gear::Setup(this, Hull);
		Hull->SetRelativeScale3D(FVector::OneVector);
		Hull->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		if (Canopy)  { Canopy->SetVisibility(false);  Canopy->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (EngineL) { EngineL->SetVisibility(false); EngineL->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (EngineR) { EngineR->SetVisibility(false); EngineR->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (Gear)    { Gear->SetVisibility(false);    Gear->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		TArray<UPointLightComponent*> ExistingLights;
		GetComponents<UPointLightComponent>(ExistingLights);
		for (UPointLightComponent* OldL : ExistingLights)
		{
			if (OldL) { OldL->DestroyComponent(); }
		}
		const TCHAR* ThrusterSockets[] = { TEXT("Fan_FL"), TEXT("Fan_FR"), TEXT("Fan_ML"), TEXT("Fan_MR"), TEXT("Fan_RL"), TEXT("Fan_RR"), TEXT("Thruster_FL"), TEXT("Thruster_FR"), TEXT("Thruster_RL"), TEXT("Thruster_RR") };
		for (const TCHAR* Sock : ThrusterSockets)
		{
			if (Hull->DoesSocketExist(Sock))
			{
				UPointLightComponent* TL = NewObject<UPointLightComponent>(this);
				TL->ComponentTags.Add(TEXT("SkiffThrusterLight"));
				TL->SetLightColor(FLinearColor(0.18f, 0.88f, 1.0f));
				TL->SetIntensity(1800.f);
				TL->SetAttenuationRadius(320.f);
				TL->SetupAttachment(Hull, Sock);
				TL->RegisterComponent();
			}
		}
		SkyburnProtocolSnapLoanSkiffToFloor(this);
		return;
	}
	
	auto Assign = [](UStaticMeshComponent* Comp, const TCHAR* Token)
	{
		if (!Comp)
		{
			return;
		}
		if (UStaticMesh* Mesh = LoadShipPart(Token))
		{
			Comp->SetStaticMesh(Mesh);
			Comp->SetRelativeScale3D(FVector::OneVector);
			const FBoxSphereBounds Bounds = Mesh->GetBounds();
			UE_LOG(LogTemp, Log, TEXT("SHIPMESH %s=%s extent=(%.0f,%.0f,%.0f)"),
				Token, *Mesh->GetName(), Bounds.BoxExtent.X, Bounds.BoxExtent.Y, Bounds.BoxExtent.Z);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SHIPMESH %s=missing"), Token);
		}
		Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	};
	Assign(Hull, TEXT("Hull"));
	Assign(Canopy, TEXT("Canopy"));
	Assign(EngineL, TEXT("EngineL"));
	Assign(EngineR, TEXT("EngineR"));
	Assign(Gear, TEXT("Gear"));
	SkyburnProtocolPaintLoanSkiff(Hull);
	SkyburnProtocolPaintLoanSkiff(Canopy);
	SkyburnProtocolPaintLoanSkiff(EngineL);
	SkyburnProtocolPaintLoanSkiff(EngineR);
	SkyburnProtocolPaintLoanSkiff(Gear);
	SkyburnProtocolFitLoanSkiff(this, Hull, Canopy, EngineL);
}
