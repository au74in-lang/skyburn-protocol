// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenStationLayout.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

TArray<FHavenStationRow> FHavenStationLayout::Rows;
bool FHavenStationLayout::bLoaded = false;

static FHavenStationRow MakeRow(const TCHAR* Id, EHavenStationKind Kind, ESkyburnProtocolCasinoGame Game, const FVector& Offset, const FVector& Island, float Yaw, const TCHAR* Name, const TCHAR* Prompt, bool bEnabled = true)
{
	FHavenStationRow Row;
	Row.StationId = FName(Id);
	Row.Kind = Kind;
	Row.CasinoGame = Game;
	Row.StartOffset = Offset;
	Row.IslandLocation = Island;
	Row.Yaw = Yaw;
	Row.DisplayName = Name;
	Row.PromptAction = Prompt;
	Row.bEnabled = bEnabled;
	return Row;
}

void FHavenStationLayout::LoadDefaults()
{
	Rows.Reset();
	// Offsets are from Player Start so L_Haven can be tested immediately.
	// IslandLocation is the L_Haven_Island reuse table: plaza at origin, +X east, +Y north.
	Rows.Add(MakeRow(TEXT("roulette"), EHavenStationKind::RouletteTable, ESkyburnProtocolCasinoGame::Roulette, FVector(180.f, 420.f, 0.f), FVector(-360.f, 900.f, 40.f), 180.f, TEXT("Roulette"), TEXT("Play roulette")));
	Rows.Add(MakeRow(TEXT("slots-a"), EHavenStationKind::SlotMachine, ESkyburnProtocolCasinoGame::Slots, FVector(250.f, 420.f, 0.f), FVector(-150.f, 900.f, 40.f), 180.f, TEXT("Slots A"), TEXT("Play slots")));
	Rows.Add(MakeRow(TEXT("slots-b"), EHavenStationKind::SlotMachine, ESkyburnProtocolCasinoGame::Slots, FVector(310.f, 420.f, 0.f), FVector(-90.f, 900.f, 40.f), 180.f, TEXT("Slots B"), TEXT("Play slots")));
	Rows.Add(MakeRow(TEXT("slots-c"), EHavenStationKind::SlotMachine, ESkyburnProtocolCasinoGame::Slots, FVector(370.f, 420.f, 0.f), FVector(-30.f, 900.f, 40.f), 180.f, TEXT("Slots C"), TEXT("Play slots")));
	Rows.Add(MakeRow(TEXT("slots-d"), EHavenStationKind::SlotMachine, ESkyburnProtocolCasinoGame::Slots, FVector(430.f, 420.f, 0.f), FVector(30.f, 900.f, 40.f), 180.f, TEXT("Slots D"), TEXT("Play slots")));
	Rows.Add(MakeRow(TEXT("blackjack-dealer"), EHavenStationKind::CasinoDealer, ESkyburnProtocolCasinoGame::Blackjack, FVector(500.f, 520.f, 0.f), FVector(120.f, 980.f, 90.f), 180.f, TEXT("Ivo Marsh"), TEXT("Talk to Ivo Marsh")));
	Rows.Add(MakeRow(TEXT("blackjack"), EHavenStationKind::CasinoTable, ESkyburnProtocolCasinoGame::Blackjack, FVector(500.f, 420.f, 0.f), FVector(120.f, 900.f, 40.f), 180.f, TEXT("Blackjack"), TEXT("Play blackjack")));
	Rows.Add(MakeRow(TEXT("dice-dealer"), EHavenStationKind::CasinoDealer, ESkyburnProtocolCasinoGame::Dice, FVector(600.f, 520.f, 0.f), FVector(360.f, 980.f, 90.f), 180.f, TEXT("Pell Orin"), TEXT("Talk to Pell Orin")));
	Rows.Add(MakeRow(TEXT("dice"), EHavenStationKind::CasinoTable, ESkyburnProtocolCasinoGame::Dice, FVector(600.f, 420.f, 0.f), FVector(360.f, 900.f, 40.f), 180.f, TEXT("Drift dice"), TEXT("Play drift dice")));
	Rows.Add(MakeRow(TEXT("cosmetics"), EHavenStationKind::CosmeticsKiosk, ESkyburnProtocolCasinoGame::Roulette, FVector(520.f, 80.f, 0.f), FVector(700.f, 80.f, 90.f), -90.f, TEXT("Cosmetics"), TEXT("Browse cosmetics")));
	Rows.Add(MakeRow(TEXT("quest-terminal"), EHavenStationKind::QuestTerminal, ESkyburnProtocolCasinoGame::Roulette, FVector(-420.f, 80.f, 0.f), FVector(-700.f, 80.f, 90.f), 90.f, TEXT("Haven Relay"), TEXT("Use quest terminal")));
	Rows.Add(MakeRow(TEXT("quest-giver"), EHavenStationKind::QuestGiver, ESkyburnProtocolCasinoGame::Roulette, FVector(-360.f, 20.f, 0.f), FVector(-640.f, 20.f, 90.f), 90.f, TEXT("Sera Holt"), TEXT("Talk to Sera Holt")));
	Rows.Add(MakeRow(TEXT("stall-scarf"), EHavenStationKind::MarketStall, ESkyburnProtocolCasinoGame::Roulette, FVector(-160.f, 180.f, 0.f), FVector(-180.f, 160.f, 40.f), 180.f, TEXT("Scarves"), TEXT("Browse stall")));
	Rows.Add(MakeRow(TEXT("stall-visor"), EHavenStationKind::MarketStall, ESkyburnProtocolCasinoGame::Roulette, FVector(0.f, 180.f, 0.f), FVector(0.f, 160.f, 40.f), 180.f, TEXT("Visors"), TEXT("Browse stall")));
	Rows.Add(MakeRow(TEXT("stall-paint"), EHavenStationKind::MarketStall, ESkyburnProtocolCasinoGame::Roulette, FVector(160.f, 180.f, 0.f), FVector(180.f, 160.f, 40.f), 180.f, TEXT("Ship paint"), TEXT("Browse stall")));
	Rows.Add(MakeRow(TEXT("seat-a"), EHavenStationKind::Seat, ESkyburnProtocolCasinoGame::Roulette, FVector(-220.f, -80.f, 0.f), FVector(-240.f, -120.f, 20.f), 0.f, TEXT("Bench"), TEXT("Sit")));
	Rows.Add(MakeRow(TEXT("seat-b"), EHavenStationKind::Seat, ESkyburnProtocolCasinoGame::Roulette, FVector(220.f, -80.f, 0.f), FVector(240.f, -120.f, 20.f), 0.f, TEXT("Bench"), TEXT("Sit")));
}

static EHavenStationKind ParseKind(const FString& Text)
{
	if (Text.Equals(TEXT("CasinoDealer"), ESearchCase::IgnoreCase)) return EHavenStationKind::CasinoDealer;
	if (Text.Equals(TEXT("SlotMachine"), ESearchCase::IgnoreCase)) return EHavenStationKind::SlotMachine;
	if (Text.Equals(TEXT("RouletteTable"), ESearchCase::IgnoreCase)) return EHavenStationKind::RouletteTable;
	if (Text.Equals(TEXT("CosmeticsKiosk"), ESearchCase::IgnoreCase)) return EHavenStationKind::CosmeticsKiosk;
	if (Text.Equals(TEXT("QuestTerminal"), ESearchCase::IgnoreCase)) return EHavenStationKind::QuestTerminal;
	if (Text.Equals(TEXT("QuestGiver"), ESearchCase::IgnoreCase)) return EHavenStationKind::QuestGiver;
	if (Text.Equals(TEXT("MarketStall"), ESearchCase::IgnoreCase)) return EHavenStationKind::MarketStall;
	if (Text.Equals(TEXT("Seat"), ESearchCase::IgnoreCase)) return EHavenStationKind::Seat;
	return EHavenStationKind::CasinoTable;
}

static ESkyburnProtocolCasinoGame ParseGame(const FString& Text)
{
	if (Text.Equals(TEXT("Slots"), ESearchCase::IgnoreCase)) return ESkyburnProtocolCasinoGame::Slots;
	if (Text.Equals(TEXT("Blackjack"), ESearchCase::IgnoreCase)) return ESkyburnProtocolCasinoGame::Blackjack;
	if (Text.Equals(TEXT("Dice"), ESearchCase::IgnoreCase)) return ESkyburnProtocolCasinoGame::Dice;
	return ESkyburnProtocolCasinoGame::Roulette;
}

bool FHavenStationLayout::LoadCsv()
{
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/DT_HavenStations.csv");
	FString Csv;
	if (!FFileHelper::LoadFileToString(Csv, *Path))
	{
		return false;
	}

	TArray<FString> Lines;
	Csv.ParseIntoArrayLines(Lines);
	TArray<FHavenStationRow> Loaded;
	for (int32 i = 1; i < Lines.Num(); ++i)
	{
		TArray<FString> Cells;
		Lines[i].ParseIntoArray(Cells, TEXT(","), false);
		if (Cells.Num() < 12)
		{
			continue;
		}
		FHavenStationRow Row;
		Row.StationId = FName(*Cells[0]);
		Row.Kind = ParseKind(Cells[1]);
		Row.CasinoGame = ParseGame(Cells[2]);
		Row.StartOffset = FVector(FCString::Atof(*Cells[3]), FCString::Atof(*Cells[4]), FCString::Atof(*Cells[5]));
		Row.IslandLocation = FVector(FCString::Atof(*Cells[6]), FCString::Atof(*Cells[7]), FCString::Atof(*Cells[8]));
		Row.Yaw = FCString::Atof(*Cells[9]);
		Row.DisplayName = Cells[10];
		Row.PromptAction = Cells[11];
		Row.bEnabled = Cells.Num() < 13 || !Cells[12].Equals(TEXT("false"), ESearchCase::IgnoreCase);
		Loaded.Add(Row);
	}
	if (Loaded.Num() == 0)
	{
		return false;
	}
	Rows = MoveTemp(Loaded);
	return true;
}

void FHavenStationLayout::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;
	if (!LoadCsv())
	{
		LoadDefaults();
	}
}

const TArray<FHavenStationRow>& FHavenStationLayout::GetRows()
{
	EnsureLoaded();
	return Rows;
}

void FHavenStationLayout::Reload()
{
	bLoaded = false;
	EnsureLoaded();
}
