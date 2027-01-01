// Copyright Skyburn Protocol. All Rights Reserved.

#include "World/WorldLayoutActor.h"
#include "World/AtmosphereBoundaryVolume.h"
#include "World/SkyburnProtocolWorldLayout.h"
#include "World/OrbitalStationAnchor.h"
#include "World/PlanetSkyRig.h"
#include "World/SearchlightRoute.h"
#include "World/WorldSiteMarker.h"
#include "Loot/HavenCasinoActor.h"
#include "Loot/HomesteadPlot.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AWorldLayoutActor::AWorldLayoutActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}

bool AWorldLayoutActor::WorldHasAuthoredLandscape(UWorld* World)
{
	if (!World)
	{
		return false;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor)
		{
			continue;
		}
		const FString ClassName = Actor->GetClass()->GetName();
		if (ClassName.Contains(TEXT("Landscape")))
		{
			return true;
		}
	}

	for (TActorIterator<AWorldLayoutActor> It(World); It; ++It)
	{
		if (AWorldLayoutActor* Layout = *It)
		{
			if (Layout->bAuthoredMap)
			{
				return true;
			}
		}
	}
	return false;
}

AWorldLayoutActor* AWorldLayoutActor::EnsureInWorld(UWorld* World, ESkyburnProtocolPlanet Planet)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AWorldLayoutActor> It(World); It; ++It)
	{
		if (AWorldLayoutActor* Existing = *It)
		{
			Existing->BuildForPlanet(Planet);
			return Existing;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AWorldLayoutActor* Layout = World->SpawnActor<AWorldLayoutActor>(AWorldLayoutActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Layout->BuildForPlanet(Planet);
		return Layout;
	}
	return nullptr;
}

void AWorldLayoutActor::BuildForPlanet(ESkyburnProtocolPlanet InPlanet)
{
	Planet = InPlanet;
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	APlanetSkyRig::EnsureInWorld(GetWorld(), Planet);
	EnsureAtmosphere();
	EnsurePlayerStart();
	EnsureContractSites();

	if (bAuthoredMap || WorldHasAuthoredLandscape(GetWorld()))
	{
		return;
	}

	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead:
		BuildHomestead();
		break;
	case ESkyburnProtocolPlanet::Ashwake:
		BuildAshwake();
		break;
	case ESkyburnProtocolPlanet::Haven:
	default:
		BuildHaven();
		break;
	}
}

void AWorldLayoutActor::EnsureAtmosphere()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AAtmosphereBoundaryVolume* Existing = AAtmosphereBoundaryVolume::FindInWorld(this))
	{
		Existing->ConfigureForPlanet(Planet);
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AAtmosphereBoundaryVolume* Volume = World->SpawnActor<AAtmosphereBoundaryVolume>(AAtmosphereBoundaryVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Volume->ConfigureForPlanet(Planet);
	}
}

void AWorldLayoutActor::EnsurePlayerStart()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(World, APlayerStart::StaticClass(), Starts);
	if (Starts.Num() > 0)
	{
		return;
	}

	const SkyburnProtocolWorld::FPlanetWorldSpec Spec = SkyburnProtocolWorld::GetPlanetSpec(Planet);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), Spec.PlayerStart, FRotator::ZeroRotator, Params);
}

AActor* AWorldLayoutActor::SpawnMesh(const FVector& Location, const FRotator& Rotation, const FVector& Scale, const FLinearColor& Color, bool bCollision)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, Rotation, Params);
	if (!Actor)
	{
		return nullptr;
	}

	if (UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent())
	{
		Mesh->SetMobility(EComponentMobility::Static);
		if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		{
			Mesh->SetStaticMesh(Cube);
		}
		Mesh->SetWorldScale3D(Scale);
		Mesh->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR")))
		{
			Mesh->SetMaterial(0, Master);
		}
		if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
			MID->SetScalarParameterValue(TEXT("Roughness"), 0.74f);
			MID->SetScalarParameterValue(TEXT("Metallic"), 0.05f);
		}
	}
	return Actor;
}

void AWorldLayoutActor::SpawnTerrainPatch(const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	SpawnMesh(Location, FRotator::ZeroRotator, Scale, Color, true);
}

void AWorldLayoutActor::SpawnCover(const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	SpawnMesh(Location, FRotator::ZeroRotator, Scale, Color, true);
}

AWorldSiteMarker* AWorldLayoutActor::SpawnMarker(FName Id, ESkyburnProtocolWorldSiteKind Kind, const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (AWorldSiteMarker* Existing = AWorldSiteMarker::FindById(this, Id))
	{
		return Existing;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AWorldSiteMarker* Marker = World->SpawnActor<AWorldSiteMarker>(AWorldSiteMarker::StaticClass(), Location, FRotator::ZeroRotator, Params))
	{
		Marker->Configure(Id, Kind, Color, Scale);
		return Marker;
	}
	return nullptr;
}

ASearchlightRoute* AWorldLayoutActor::SpawnRoute(FName RouteId, const TArray<FVector>& Points, float AltitudeCm)
{
	UWorld* World = GetWorld();
	if (!World || Points.Num() == 0)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASearchlightRoute* Route = World->SpawnActor<ASearchlightRoute>(ASearchlightRoute::StaticClass(), Points[0], FRotator::ZeroRotator, Params))
	{
		Route->RouteId = RouteId;
		Route->SuggestedAltitudeCm = AltitudeCm;
		Route->SetRoutePoints(Points);
		return Route;
	}
	return nullptr;
}

AOrbitalStationAnchor* AWorldLayoutActor::SpawnOrbitalAnchor(FName PlotId, const FVector& PlotLocation, bool bTier4)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (AOrbitalStationAnchor* Existing = AOrbitalStationAnchor::FindForPlot(this, PlotId))
	{
		return Existing;
	}

	const FVector Loc(PlotLocation.X, PlotLocation.Y, bTier4 ? 32000.f : 26000.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AOrbitalStationAnchor* Anchor = World->SpawnActor<AOrbitalStationAnchor>(AOrbitalStationAnchor::StaticClass(), Loc, FRotator::ZeroRotator, Params))
	{
		Anchor->Configure(PlotId, bTier4 ? ESkyburnProtocolHomeTier::T4 : ESkyburnProtocolHomeTier::T3);
		return Anchor;
	}
	return nullptr;
}

void AWorldLayoutActor::EnsureContractSites()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FString MapName = World->GetMapName();
	const bool bHomesteadMap = MapName.Contains(TEXT("Homestead")) || Planet == ESkyburnProtocolPlanet::Homestead;
	const bool bAshwakeMap = MapName.Contains(TEXT("Ashwake")) || Planet == ESkyburnProtocolPlanet::Ashwake;
	if (bHomesteadMap)
	{
		TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
		SkyburnProtocolWorld::GetHomesteadPlots(Plots);
		for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
		{
			const bool bTier4 = (FCString::Strcmp(Plot.SizeName, TEXT("Large")) == 0);
			SpawnOrbitalAnchor(Plot.PlotId, Plot.Location, bTier4);
			if (!AWorldSiteMarker::FindById(this, FName(*FString::Printf(TEXT("PlotPad_%s"), Plot.PlotId))))
			{
				const FLinearColor PadColor(0.34f, 0.40f, 0.24f);
				SpawnHexPad(Plot.PlotId, Plot.Price, Plot.Location, Plot.HexRadiusCm, Plot.PadHeightCm, PadColor);
			}
		}
	}
	else if (bAshwakeMap)
	{
		SpawnMarker(TEXT("Ashwake_Vault_Town"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(1400.f, 0.f, 70.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
		SpawnMarker(TEXT("Ashwake_Vault_Docks"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(-400.f, -8400.f, 100.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
		SpawnMarker(TEXT("Ashwake_Vault_Ridge"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(200.f, 8600.f, 520.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
		SpawnMarker(TEXT("Ashwake_ExtractPad_West"), ESkyburnProtocolWorldSiteKind::ExtractPad, FVector(-2800.f, -8000.f, 90.f), FVector(12.f, 12.f, 0.25f), FLinearColor(0.22f, 0.21f, 0.20f));
		SpawnMarker(TEXT("Ashwake_ExtractPad_East"), ESkyburnProtocolWorldSiteKind::ExtractPad, FVector(2800.f, -8000.f, 90.f), FVector(12.f, 12.f, 0.25f), FLinearColor(0.22f, 0.21f, 0.20f));

		TArray<ASearchlightRoute*> Routes;
		ASearchlightRoute::FindAll(this, Routes);
		if (Routes.Num() == 0)
		{
			const float PatrolZ = 900.f;
			SpawnRoute(TEXT("Ashwake_Searchlight_Alleys"), {
				FVector(900.f, -900.f, PatrolZ),
				FVector(2700.f, -900.f, PatrolZ),
				FVector(2700.f, 900.f, PatrolZ),
				FVector(900.f, 900.f, PatrolZ)
			}, PatrolZ);
			SpawnRoute(TEXT("Ashwake_Searchlight_Docks"), {
				FVector(-3000.f, -8600.f, PatrolZ + 80.f),
				FVector(3000.f, -8600.f, PatrolZ + 80.f),
				FVector(3000.f, -7400.f, PatrolZ + 80.f),
				FVector(-3000.f, -7400.f, PatrolZ + 80.f)
			}, PatrolZ + 80.f);
			SpawnRoute(TEXT("Ashwake_Searchlight_River"), {
				FVector(-800.f, 4000.f, PatrolZ),
				FVector(800.f, 1200.f, PatrolZ),
				FVector(600.f, -1800.f, PatrolZ),
				FVector(-600.f, -1800.f, PatrolZ)
			}, PatrolZ);
		}
	}
	else
	{
		SpawnMarker(TEXT("Haven_LandingPad_A"), ESkyburnProtocolWorldSiteKind::LandingPad, FVector(-900.f, -2400.f, 20.f), FVector(14.f, 14.f, 0.25f), FLinearColor(0.25f, 0.26f, 0.28f));
		SpawnMarker(TEXT("Haven_Hangar"), ESkyburnProtocolWorldSiteKind::Hangar, FVector(0.f, -3600.f, 280.f), FVector(28.f, 16.f, 6.f), FLinearColor(0.32f, 0.34f, 0.36f));
		SpawnMarker(TEXT("Haven_Casino"), ESkyburnProtocolWorldSiteKind::Casino, FVector(0.f, 1800.f, 40.f), FVector(22.f, 16.f, 0.2f), FLinearColor(0.18f, 0.42f, 0.55f));
		SpawnMarker(TEXT("Haven_CosmeticsShop"), ESkyburnProtocolWorldSiteKind::CosmeticsShop, FVector(2200.f, 400.f, 180.f), FVector(8.f, 7.f, 3.6f), FLinearColor(0.46f, 0.34f, 0.28f));
		SpawnMarker(TEXT("Haven_Quest_MiraQuill"), ESkyburnProtocolWorldSiteKind::QuestNpc, FVector(-1800.f, 200.f, 90.f), FVector(1.2f, 1.2f, 1.8f), FLinearColor(0.55f, 0.48f, 0.32f));
		SpawnMarker(TEXT("Haven_Quest_OrrinBell"), ESkyburnProtocolWorldSiteKind::QuestNpc, FVector(1800.f, -400.f, 90.f), FVector(1.2f, 1.2f, 1.8f), FLinearColor(0.42f, 0.46f, 0.52f));
	}
}

void AWorldLayoutActor::SpawnCasinoTable(ESkyburnProtocolCasinoGame Game, const FVector& Location)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AHavenCasinoActor* Table = World->SpawnActor<AHavenCasinoActor>(AHavenCasinoActor::StaticClass(), Location, FRotator::ZeroRotator, Params))
	{
		Table->Game = Game;
	}
}

void AWorldLayoutActor::SpawnHexPad(FName PlotId, int32 Price, const FVector& Center, float RadiusCm, float HeightCm, const FLinearColor& Color)
{
	const float DiameterScale = (RadiusCm * 2.f) / 100.f;
	AWorldSiteMarker* Pad = SpawnMarker(
		FName(*FString::Printf(TEXT("PlotPad_%s"), *PlotId.ToString())),
		ESkyburnProtocolWorldSiteKind::PlotPad,
		FVector(Center.X, Center.Y, HeightCm),
		FVector(DiameterScale, DiameterScale * 0.866f, 0.18f),
		Color);
	if (Pad)
	{
		Pad->PlotId = PlotId;
		Pad->PlotPrice = Price;
	}

	for (int32 i = 0; i < 6; ++i)
	{
		const FVector Corner = SkyburnProtocolWorld::HexCorner(Center, RadiusCm, i, HeightCm + 20.f);
		SpawnMesh(Corner, FRotator(0.f, 60.f * i, 0.f), FVector(0.35f, 0.35f, 0.8f), Color * 0.75f, true);
	}
}

void AWorldLayoutActor::SpawnHomesteadPlots()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> ExistingPlots;
	UGameplayStatics::GetAllActorsOfClass(World, AHomesteadPlot::StaticClass(), ExistingPlots);

	TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
	SkyburnProtocolWorld::GetHomesteadPlots(Plots);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
	{
		const FLinearColor PadColor = (Plot.Price >= 125)
			? FLinearColor(0.42f, 0.36f, 0.22f)
			: (Plot.Price <= 80 ? FLinearColor(0.30f, 0.42f, 0.28f) : FLinearColor(0.34f, 0.40f, 0.24f));
		SpawnHexPad(Plot.PlotId, Plot.Price, Plot.Location, Plot.HexRadiusCm, Plot.PadHeightCm, PadColor);

		if (ExistingPlots.Num() == 0)
		{
			if (AHomesteadPlot* Claim = World->SpawnActor<AHomesteadPlot>(AHomesteadPlot::StaticClass(), Plot.Location + FVector(0.f, 0.f, 20.f), FRotator::ZeroRotator, Params))
			{
				Claim->SetPlotId(Plot.PlotId);
				Claim->ClaimCost = Plot.Price;
			}
		}

		const bool bTier4 = (FCString::Strcmp(Plot.SizeName, TEXT("Large")) == 0);
		SpawnOrbitalAnchor(Plot.PlotId, Plot.Location, bTier4);
	}
}

void AWorldLayoutActor::BuildHaven()
{
	const FLinearColor Concrete(0.40f, 0.38f, 0.34f);
	const FLinearColor Hangar(0.32f, 0.34f, 0.36f);
	const FLinearColor Neon(0.18f, 0.42f, 0.55f);
	const FLinearColor Interior(0.22f, 0.16f, 0.14f);
	const FLinearColor Shop(0.46f, 0.34f, 0.28f);

	SpawnTerrainPatch(FVector(0.f, 0.f, -50.f), FVector(220.f, 220.f, 1.f), Concrete);
	SpawnTerrainPatch(FVector(0.f, -800.f, -20.f), FVector(70.f, 50.f, 0.4f), FLinearColor(0.28f, 0.29f, 0.30f));

	// Arrival pads and hangar district, south of spawn.
	SpawnMarker(TEXT("Haven_LandingPad_A"), ESkyburnProtocolWorldSiteKind::LandingPad, FVector(-900.f, -2400.f, 20.f), FVector(14.f, 14.f, 0.25f), FLinearColor(0.25f, 0.26f, 0.28f));
	SpawnMarker(TEXT("Haven_LandingPad_B"), ESkyburnProtocolWorldSiteKind::LandingPad, FVector(900.f, -2400.f, 20.f), FVector(14.f, 14.f, 0.25f), FLinearColor(0.25f, 0.26f, 0.28f));
	SpawnMarker(TEXT("Haven_Hangar"), ESkyburnProtocolWorldSiteKind::Hangar, FVector(0.f, -3600.f, 280.f), FVector(28.f, 16.f, 6.f), Hangar);
	SpawnCover(FVector(-1500.f, -3600.f, 220.f), FVector(2.f, 16.f, 5.f), Hangar * 0.8f);
	SpawnCover(FVector(1500.f, -3600.f, 220.f), FVector(2.f, 16.f, 5.f), Hangar * 0.8f);
	SpawnCover(FVector(0.f, -4400.f, 220.f), FVector(28.f, 1.4f, 5.f), Hangar * 0.8f);

	// Neon Wake casino: exterior shell plus a walk-in interior.
	SpawnMarker(TEXT("Haven_Casino"), ESkyburnProtocolWorldSiteKind::Casino, FVector(0.f, 1800.f, 40.f), FVector(22.f, 16.f, 0.2f), Neon);
	SpawnCover(FVector(0.f, 1800.f, 280.f), FVector(22.f, 16.f, 0.35f), Interior); // floor already marked; roof
	SpawnMesh(FVector(0.f, 1800.f, 520.f), FRotator::ZeroRotator, FVector(22.f, 16.f, 0.3f), Interior, true);
	SpawnCover(FVector(-1100.f, 1800.f, 280.f), FVector(0.4f, 16.f, 5.2f), Neon * 0.7f);
	SpawnCover(FVector(1100.f, 1800.f, 280.f), FVector(0.4f, 16.f, 5.2f), Neon * 0.7f);
	SpawnCover(FVector(0.f, 2600.f, 280.f), FVector(22.f, 0.4f, 5.2f), Neon * 0.7f);
	SpawnCover(FVector(-700.f, 1000.f, 280.f), FVector(8.f, 0.4f, 5.2f), Neon * 0.7f);
	SpawnCover(FVector(700.f, 1000.f, 280.f), FVector(8.f, 0.4f, 5.2f), Neon * 0.7f);
	SpawnCover(FVector(-400.f, 1800.f, 180.f), FVector(3.5f, 1.2f, 1.6f), FLinearColor(0.35f, 0.12f, 0.18f));
	SpawnCover(FVector(400.f, 2100.f, 180.f), FVector(1.2f, 3.5f, 1.6f), FLinearColor(0.12f, 0.28f, 0.38f));

	TArray<AActor*> ExistingTables;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AHavenCasinoActor::StaticClass(), ExistingTables);
	const FVector CasinoOrigin = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Casino"), FVector(0.f, 1800.f, 40.f), 10.f);
	if (ExistingTables.Num() == 0)
	{
		SpawnCasinoTable(ESkyburnProtocolCasinoGame::Roulette, CasinoOrigin + FVector(-450.f, -100.f, 0.f));
		SpawnCasinoTable(ESkyburnProtocolCasinoGame::Slots, CasinoOrigin + FVector(-150.f, -100.f, 0.f));
		SpawnCasinoTable(ESkyburnProtocolCasinoGame::Blackjack, CasinoOrigin + FVector(150.f, -100.f, 0.f));
		SpawnCasinoTable(ESkyburnProtocolCasinoGame::Dice, CasinoOrigin + FVector(450.f, -100.f, 0.f));
	}
	else
	{
		int32 Index = 0;
		const FVector Offsets[] = {
			FVector(-450.f, -100.f, 0.f), FVector(-150.f, -100.f, 0.f),
			FVector(150.f, -100.f, 0.f), FVector(450.f, -100.f, 0.f)
		};
		for (AActor* Actor : ExistingTables)
		{
			if (Actor)
			{
				Actor->SetActorLocation(CasinoOrigin + Offsets[Index % 4]);
				++Index;
			}
		}
	}

	SpawnMarker(TEXT("Haven_CosmeticsShop"), ESkyburnProtocolWorldSiteKind::CosmeticsShop, FVector(2200.f, 400.f, 180.f), FVector(8.f, 7.f, 3.6f), Shop);
	SpawnMarker(TEXT("Haven_Quest_MiraQuill"), ESkyburnProtocolWorldSiteKind::QuestNpc, FVector(-1800.f, 200.f, 90.f), FVector(1.2f, 1.2f, 1.8f), FLinearColor(0.55f, 0.48f, 0.32f));
	SpawnMarker(TEXT("Haven_Quest_OrrinBell"), ESkyburnProtocolWorldSiteKind::QuestNpc, FVector(1800.f, -400.f, 90.f), FVector(1.2f, 1.2f, 1.8f), FLinearColor(0.42f, 0.46f, 0.52f));
}

void AWorldLayoutActor::BuildHomestead()
{
	const FLinearColor Grass(0.27f, 0.38f, 0.20f);
	const FLinearColor Meadow(0.32f, 0.42f, 0.22f);
	const FLinearColor Ridge(0.36f, 0.34f, 0.24f);
	const FLinearColor Shore(0.30f, 0.40f, 0.34f);

	SpawnTerrainPatch(FVector(0.f, 0.f, -60.f), FVector(420.f, 420.f, 1.2f), Grass);
	SpawnTerrainPatch(FVector(0.f, 0.f, -10.f), FVector(80.f, 80.f, 0.25f), Meadow);
	SpawnTerrainPatch(FVector(-4800.f, -2800.f, 180.f), FVector(70.f, 55.f, 4.2f), Ridge);
	SpawnTerrainPatch(FVector(4200.f, 1800.f, -20.f), FVector(50.f, 40.f, 0.3f), Shore);
	SpawnTerrainPatch(FVector(-3800.f, 3600.f, -30.f), FVector(42.f, 38.f, 0.25f), FLinearColor(0.24f, 0.36f, 0.26f));
	SpawnCover(FVector(-6200.f, -3600.f, 520.f), FVector(8.f, 18.f, 6.f), Ridge * 0.85f);
	SpawnCover(FVector(5600.f, 2600.f, 40.f), FVector(18.f, 6.f, 0.4f), FLinearColor(0.18f, 0.32f, 0.38f));

	SpawnHomesteadPlots();
}

void AWorldLayoutActor::BuildAshwake()
{
	const FLinearColor Dust(0.30f, 0.24f, 0.20f);
	const FLinearColor Ridge(0.26f, 0.22f, 0.18f);
	const FLinearColor Shelf(0.28f, 0.25f, 0.22f);
	const FLinearColor Dock(0.22f, 0.21f, 0.20f);
	const FLinearColor Water(0.10f, 0.20f, 0.26f);
	const FLinearColor Alley(0.18f, 0.16f, 0.15f);
	const FLinearColor Town(0.27f, 0.23f, 0.19f);
	const FLinearColor Cover(0.24f, 0.22f, 0.20f);

	// Height variation: basin floor, north ridge, west shelf, south dock shelf.
	SpawnTerrainPatch(FVector(0.f, 0.f, -50.f), FVector(520.f, 520.f, 1.f), Dust);
	SpawnTerrainPatch(FVector(0.f, 9000.f, 380.f), FVector(180.f, 70.f, 8.f), Ridge);
	SpawnTerrainPatch(FVector(-7000.f, 1000.f, 220.f), FVector(70.f, 140.f, 5.f), Shelf);
	SpawnTerrainPatch(FVector(0.f, -7800.f, 80.f), FVector(160.f, 55.f, 2.2f), Dock);
	SpawnTerrainPatch(FVector(6200.f, 800.f, 160.f), FVector(55.f, 90.f, 3.6f), Shelf);

	// River from the high ground through the bowl to the docks.
	SpawnMesh(FVector(0.f, 6200.f, 40.f), FRotator(0.f, 8.f, 0.f), FVector(8.f, 40.f, 0.12f), Water, false);
	SpawnMesh(FVector(400.f, 2200.f, -8.f), FRotator(0.f, 18.f, 0.f), FVector(10.f, 48.f, 0.12f), Water, false);
	SpawnMesh(FVector(-200.f, -2200.f, -12.f), FRotator(0.f, -12.f, 0.f), FVector(12.f, 52.f, 0.12f), Water, false);
	SpawnMesh(FVector(200.f, -6400.f, -16.f), FRotator::ZeroRotator, FVector(16.f, 36.f, 0.12f), Water, false);
	SpawnCover(FVector(-700.f, 1800.f, 40.f), FVector(2.4f, 10.f, 1.1f), Ridge); // vaultable bank
	SpawnCover(FVector(900.f, -400.f, 50.f), FVector(2.2f, 14.f, 1.6f), Ridge);

	// Industrial docks and extract-friendly open sky.
	SpawnMarker(TEXT("Ashwake_Docks"), ESkyburnProtocolWorldSiteKind::ExtractPad, FVector(0.f, -8200.f, 90.f), FVector(36.f, 18.f, 0.3f), Dock);
	SpawnMarker(TEXT("Ashwake_ExtractPad_West"), ESkyburnProtocolWorldSiteKind::ExtractPad, FVector(-2800.f, -8000.f, 90.f), FVector(12.f, 12.f, 0.25f), Dock);
	SpawnMarker(TEXT("Ashwake_ExtractPad_East"), ESkyburnProtocolWorldSiteKind::ExtractPad, FVector(2800.f, -8000.f, 90.f), FVector(12.f, 12.f, 0.25f), Dock);
	SpawnCover(FVector(-1800.f, -7600.f, 280.f), FVector(2.f, 2.f, 8.f), Dock);
	SpawnCover(FVector(1800.f, -7600.f, 280.f), FVector(2.f, 2.f, 8.f), Dock);
	SpawnCover(FVector(-1800.f, -7600.f, 700.f), FVector(10.f, 1.2f, 0.4f), Dock);
	SpawnCover(FVector(-900.f, -8600.f, 140.f), FVector(4.f, 3.f, 2.2f), Cover);
	SpawnCover(FVector(1100.f, -8500.f, 140.f), FVector(5.f, 2.4f, 2.4f), Cover);

	// Town district and dense alleys with multi-level cover.
	SpawnMarker(TEXT("Ashwake_Town"), ESkyburnProtocolWorldSiteKind::Generic, FVector(1800.f, -400.f, 40.f), FVector(28.f, 22.f, 0.2f), Town);
	SpawnCover(FVector(900.f, -200.f, 180.f), FVector(1.4f, 16.f, 4.f), Alley);
	SpawnCover(FVector(1500.f, -200.f, 180.f), FVector(1.4f, 16.f, 4.f), Alley);
	SpawnCover(FVector(2100.f, -200.f, 180.f), FVector(1.4f, 16.f, 4.f), Alley);
	SpawnCover(FVector(2700.f, 200.f, 180.f), FVector(16.f, 1.4f, 4.f), Alley);
	SpawnCover(FVector(1200.f, 600.f, 180.f), FVector(14.f, 1.4f, 4.f), Alley);
	SpawnCover(FVector(1500.f, -200.f, 420.f), FVector(8.f, 6.f, 0.35f), Cover); // catwalk
	SpawnCover(FVector(2100.f, 400.f, 520.f), FVector(6.f, 6.f, 0.35f), Cover);
	SpawnCover(FVector(1800.f, 100.f, 280.f), FVector(2.2f, 2.2f, 5.2f), Town);
	SpawnCover(FVector(500.f, 0.f, 90.f), FVector(3.f, 8.f, 2.f), Cover);
	SpawnCover(FVector(900.f, 300.f, 90.f), FVector(4.f, 2.f, 2.f), Cover);
	SpawnCover(FVector(900.f, -300.f, 190.f), FVector(6.f, 6.f, 0.4f), Cover);
	SpawnCover(FVector(1200.f, 0.f, 90.f), FVector(2.f, 10.f, 3.f), Cover);
	SpawnCover(FVector(200.f, -500.f, 150.f), FVector(5.f, 5.f, 3.5f), Cover);

	// Multi-level cover shelves west and east.
	SpawnMarker(TEXT("Ashwake_CoverShelf_West"), ESkyburnProtocolWorldSiteKind::CoverShelf, FVector(-6200.f, 800.f, 280.f), FVector(16.f, 22.f, 0.3f), Shelf);
	SpawnCover(FVector(-6200.f, 800.f, 420.f), FVector(10.f, 8.f, 0.35f), Cover);
	SpawnCover(FVector(-5800.f, 1400.f, 560.f), FVector(6.f, 6.f, 0.35f), Cover);
	SpawnMarker(TEXT("Ashwake_CoverShelf_East"), ESkyburnProtocolWorldSiteKind::CoverShelf, FVector(6400.f, 600.f, 240.f), FVector(14.f, 18.f, 0.3f), Shelf);
	SpawnCover(FVector(6400.f, 600.f, 400.f), FVector(8.f, 8.f, 0.35f), Cover);

	// Vault terminal sites. Raids still spawns the terminals; World marks the rooms.
	SpawnMarker(TEXT("Ashwake_Vault_Town"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(1400.f, 0.f, 70.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
	SpawnMarker(TEXT("Ashwake_Vault_Docks"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(-400.f, -8400.f, 100.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
	SpawnMarker(TEXT("Ashwake_Vault_Ridge"), ESkyburnProtocolWorldSiteKind::VaultSite, FVector(200.f, 8600.f, 520.f), FVector(3.2f, 3.2f, 0.4f), FLinearColor(0.35f, 0.28f, 0.16f));
	SpawnCover(FVector(1400.f, 0.f, 220.f), FVector(6.f, 6.f, 3.2f), Town);

	// Sparse rock / scrub stand-ins until PCG graphs exist.
	for (int32 i = 0; i < 18; ++i)
	{
		const float X = -8000.f + (i % 6) * 2800.f;
		const float Y = -5000.f + (i / 6) * 4200.f;
		if (FMath::Abs(X) < 1600.f && Y > -1200.f && Y < 1600.f)
		{
			continue;
		}
		SpawnCover(FVector(X, Y, 70.f), FVector(1.6f + (i % 3) * 0.4f, 1.4f, 1.1f + (i % 2) * 0.5f), Ridge);
	}

	TArray<ASearchlightRoute*> ExistingRoutes;
	ASearchlightRoute::FindAll(this, ExistingRoutes);
	if (ExistingRoutes.Num() > 0)
	{
		return;
	}

	const float PatrolZ = 900.f;
	SpawnRoute(TEXT("Ashwake_Searchlight_Alleys"), {
		FVector(900.f, -900.f, PatrolZ),
		FVector(2700.f, -900.f, PatrolZ),
		FVector(2700.f, 900.f, PatrolZ),
		FVector(900.f, 900.f, PatrolZ)
	}, PatrolZ);
	SpawnRoute(TEXT("Ashwake_Searchlight_Docks"), {
		FVector(-3000.f, -8600.f, PatrolZ + 80.f),
		FVector(3000.f, -8600.f, PatrolZ + 80.f),
		FVector(3000.f, -7400.f, PatrolZ + 80.f),
		FVector(-3000.f, -7400.f, PatrolZ + 80.f)
	}, PatrolZ + 80.f);
	SpawnRoute(TEXT("Ashwake_Searchlight_River"), {
		FVector(-800.f, 4000.f, PatrolZ),
		FVector(800.f, 1200.f, PatrolZ),
		FVector(600.f, -1800.f, PatrolZ),
		FVector(-600.f, -1800.f, PatrolZ)
	}, PatrolZ);
}
