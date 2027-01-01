// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakePlayerState.h"
#include "Combat/DriftwakeAbilitySystemComponent.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Net/UnrealNetwork.h"

ADriftwakePlayerState::ADriftwakePlayerState()
{
	SetNetUpdateFrequency(100.f);

	AbilitySystem = CreateDefaultSubobject<UDriftwakeAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UDriftwakeAttributeSet>(TEXT("AttributeSet"));
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));

	OwnedCosmetics.Add(TEXT("frame-male"));
	OwnedCosmetics.Add(TEXT("frame-female"));
	OwnedCosmetics.Add(TEXT("helmet-stock"));
}

void ADriftwakePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakePlayerState, Currency);
	DOREPLIFETIME(ADriftwakePlayerState, OwnedShip);
	DOREPLIFETIME(ADriftwakePlayerState, HomeTier);
	DOREPLIFETIME(ADriftwakePlayerState, HomePlotId);
	DOREPLIFETIME(ADriftwakePlayerState, ConsecutiveDeaths);
	DOREPLIFETIME(ADriftwakePlayerState, LastDeathWorldTime);
	DOREPLIFETIME(ADriftwakePlayerState, GunsRank);
	DOREPLIFETIME(ADriftwakePlayerState, ArmorRank);
	DOREPLIFETIME(ADriftwakePlayerState, ShipWeaponsRank);
	DOREPLIFETIME(ADriftwakePlayerState, ShieldsRank);
	DOREPLIFETIME(ADriftwakePlayerState, EnginesRank);
	DOREPLIFETIME(ADriftwakePlayerState, CargoRank);
	DOREPLIFETIME(ADriftwakePlayerState, DefensesRank);
	DOREPLIFETIME(ADriftwakePlayerState, BusinessRank);
	DOREPLIFETIME(ADriftwakePlayerState, OwnedCosmetics);
	DOREPLIFETIME(ADriftwakePlayerState, EquippedHelmet);
	DOREPLIFETIME(ADriftwakePlayerState, EquippedSuit);
	DOREPLIFETIME(ADriftwakePlayerState, BodyPresentation);
	DOREPLIFETIME(ADriftwakePlayerState, Quests);
}

void ADriftwakePlayerState::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		EnsureQuestLog();
	}
}

UAbilitySystemComponent* ADriftwakePlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ADriftwakePlayerState::AddCurrency(int32 Delta)
{
	if (HasAuthority())
	{
		Currency = FMath::Max(0, Currency + Delta);
	}
}

bool ADriftwakePlayerState::SpendCurrency(int32 Amount)
{
	if (!HasAuthority() || Amount < 0 || Currency < Amount)
	{
		return false;
	}
	Currency -= Amount;
	return true;
}

void ADriftwakePlayerState::SetOwnedShip(EDriftwakeShipId ShipId)
{
	if (HasAuthority())
	{
		OwnedShip = ShipId;
		if (ShipId != EDriftwakeShipId::LoanSkiff)
		{
			NotifyQuestShipBought();
		}
	}
}

void ADriftwakePlayerState::SetHomeTier(EDriftwakeHomeTier Tier)
{
	if (HasAuthority())
	{
		HomeTier = Tier;
	}
}

void ADriftwakePlayerState::SetHomePlotId(FName PlotId)
{
	if (HasAuthority())
	{
		HomePlotId = PlotId;
		NotifyQuestPlotClaimed();
	}
}

int32 ADriftwakePlayerState::GetResearchRank(FName Tree) const
{
	if (Tree == TEXT("guns")) return GunsRank;
	if (Tree == TEXT("armor")) return ArmorRank;
	if (Tree == TEXT("shipWeapons")) return ShipWeaponsRank;
	if (Tree == TEXT("shields")) return ShieldsRank;
	if (Tree == TEXT("engines")) return EnginesRank;
	if (Tree == TEXT("cargo")) return CargoRank;
	if (Tree == TEXT("defenses")) return DefensesRank;
	if (Tree == TEXT("business")) return BusinessRank;
	return 0;
}

int32 ADriftwakePlayerState::ResearchCostScrip(FName Tree, int32 NextRank) const
{
	static const int32 Guns[] = { 35, 80, 150, 260 };
	static const int32 Armor[] = { 35, 85, 155, 270 };
	static const int32 ShipW[] = { 50, 110, 190, 310 };
	static const int32 Shields[] = { 50, 115, 195, 320 };
	static const int32 Engines[] = { 45, 105, 185, 300 };
	static const int32 Cargo[] = { 40, 95, 170, 280 };
	static const int32 Defenses[] = { 40, 100, 180, 290 };
	static const int32 Business[] = { 45, 110, 190, 300 };
	const int32 Index = FMath::Clamp(NextRank - 1, 0, 3);
	if (Tree == TEXT("guns")) return Guns[Index];
	if (Tree == TEXT("armor")) return Armor[Index];
	if (Tree == TEXT("shipWeapons")) return ShipW[Index];
	if (Tree == TEXT("shields")) return Shields[Index];
	if (Tree == TEXT("engines")) return Engines[Index];
	if (Tree == TEXT("cargo")) return Cargo[Index];
	if (Tree == TEXT("defenses")) return Defenses[Index];
	if (Tree == TEXT("business")) return Business[Index];
	return 0;
}

FName ADriftwakePlayerState::ResearchMaterial(FName Tree, int32 NextRank) const
{
	const int32 Rank = FMath::Clamp(NextRank, 1, 4);
	if (Rank == 4) return TEXT("relic");
	if (Tree == TEXT("guns")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("coolant") : TEXT("azure"));
	if (Tree == TEXT("armor")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("plating") : TEXT("glyph"));
	if (Tree == TEXT("shipWeapons")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("plating") : TEXT("azure"));
	if (Tree == TEXT("shields")) return Rank <= 2 ? TEXT("coolant") : TEXT("glyph");
	if (Tree == TEXT("engines")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("coolant") : TEXT("azure"));
	if (Tree == TEXT("cargo")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("plating") : TEXT("glyph"));
	if (Tree == TEXT("defenses")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("plating") : TEXT("coil"));
	if (Tree == TEXT("business")) return Rank == 1 ? TEXT("scrap") : (Rank == 2 ? TEXT("wafer") : TEXT("cipher"));
	return TEXT("scrap");
}

int32 ADriftwakePlayerState::ResearchMaterialCount(FName Tree, int32 NextRank) const
{
	if (NextRank == 1 && (Tree == TEXT("shipWeapons") || Tree == TEXT("engines") || Tree == TEXT("defenses")))
	{
		return 2;
	}
	if (NextRank == 2 && (Tree == TEXT("armor") || Tree == TEXT("shipWeapons") || Tree == TEXT("shields") || Tree == TEXT("defenses")))
	{
		return 2;
	}
	return 1;
}

bool ADriftwakePlayerState::TryBuyResearch(FName Tree)
{
	if (!HasAuthority())
	{
		return false;
	}

	const int32 Current = GetResearchRank(Tree);
	if (Current >= 4)
	{
		return false;
	}

	const int32 Next = Current + 1;
	const int32 Cost = ResearchCostScrip(Tree, Next);
	const FName Mat = ResearchMaterial(Tree, Next);
	const int32 MatCount = ResearchMaterialCount(Tree, Next);
	if (!Inventory || !SpendCurrency(Cost))
	{
		return false;
	}
	if (!Inventory->RemoveItem(Mat, MatCount))
	{
		AddCurrency(Cost);
		return false;
	}

	if (Tree == TEXT("guns")) GunsRank = Next;
	else if (Tree == TEXT("armor")) ArmorRank = Next;
	else if (Tree == TEXT("shipWeapons")) ShipWeaponsRank = Next;
	else if (Tree == TEXT("shields")) ShieldsRank = Next;
	else if (Tree == TEXT("engines")) EnginesRank = Next;
	else if (Tree == TEXT("cargo")) CargoRank = Next;
	else if (Tree == TEXT("defenses")) DefensesRank = Next;
	else if (Tree == TEXT("business")) BusinessRank = Next;
	else
	{
		AddCurrency(Cost);
		return false;
	}

	RefreshArmorFromInventory();
	return true;
}

int32 ADriftwakePlayerState::HomeUpgradeCost(EDriftwakeHomeTier NextTier) const
{
	switch (NextTier)
	{
	case EDriftwakeHomeTier::T1: return 90;
	case EDriftwakeHomeTier::T2: return 170;
	case EDriftwakeHomeTier::T3: return 280;
	case EDriftwakeHomeTier::T4: return 420;
	default: return 0;
	}
}

bool ADriftwakePlayerState::TryUpgradeHome()
{
	if (!HasAuthority() || HomeTier == EDriftwakeHomeTier::None || HomeTier == EDriftwakeHomeTier::T4)
	{
		return false;
	}

	const EDriftwakeHomeTier Next = static_cast<EDriftwakeHomeTier>(static_cast<uint8>(HomeTier) + 1);
	const int32 Cost = HomeUpgradeCost(Next);
	if (!SpendCurrency(Cost))
	{
		return false;
	}
	HomeTier = Next;
	return true;
}

bool ADriftwakePlayerState::OwnsCosmetic(FName CosmeticId) const
{
	return OwnedCosmetics.Contains(CosmeticId);
}

bool ADriftwakePlayerState::TryBuyCosmetic(FName CosmeticId)
{
	if (!HasAuthority() || OwnsCosmetic(CosmeticId))
	{
		return OwnsCosmetic(CosmeticId);
	}

	int32 Price = 0;
	if (CosmeticId == TEXT("helmet-dusk")) Price = 45;
	else if (CosmeticId == TEXT("suit-slate")) Price = 40;
	else if (CosmeticId == TEXT("suit-ember")) Price = 40;
	else if (CosmeticId == TEXT("suit-bloom")) Price = 55;
	else if (CosmeticId == TEXT("suit-night")) Price = 70;
	else if (CosmeticId == TEXT("scarf")) Price = 35;
	else if (CosmeticId == TEXT("visor")) Price = 50;
	else if (CosmeticId == TEXT("frame-male") || CosmeticId == TEXT("frame-female") || CosmeticId == TEXT("helmet-stock")) Price = 0;
	else return false;

	if (!SpendCurrency(Price))
	{
		return false;
	}
	OwnedCosmetics.Add(CosmeticId);
	EquipCosmetic(CosmeticId);
	return true;
}

void ADriftwakePlayerState::EquipCosmetic(FName CosmeticId)
{
	if (!HasAuthority() || !OwnsCosmetic(CosmeticId))
	{
		return;
	}
	if (CosmeticId == TEXT("frame-male"))
	{
		BodyPresentation = 1;
	}
	else if (CosmeticId == TEXT("frame-female"))
	{
		BodyPresentation = 2;
	}
	else if (CosmeticId.ToString().StartsWith(TEXT("helmet")))
	{
		EquippedHelmet = CosmeticId;
	}
	else if (CosmeticId.ToString().StartsWith(TEXT("suit")))
	{
		EquippedSuit = CosmeticId;
	}
}

bool ADriftwakePlayerState::HasHelmetEquipped() const
{
	return !EquippedHelmet.IsNone();
}

void ADriftwakePlayerState::SetBodyPresentation(uint8 Presentation)
{
	if (HasAuthority())
	{
		BodyPresentation = (Presentation == 2) ? 2 : 1;
	}
}

void ADriftwakePlayerState::EnsureQuestLog()
{
	if (Quests.Num() > 0)
	{
		return;
	}

	auto Add = [this](const TCHAR* Id, int32 Goal)
	{
		FDriftwakeQuestState Q;
		Q.QuestId = FName(Id);
		Q.Goal = Goal;
		Quests.Add(Q);
	};
	Add(TEXT("arm-up"), 1);
	Add(TEXT("wafers"), 2);
	Add(TEXT("raiders"), 4);
	Add(TEXT("plates"), 3);
	Add(TEXT("plot"), 1);
	Add(TEXT("relic"), 1);
	Add(TEXT("homestead"), 1);
	Add(TEXT("ship"), 1);
}

FDriftwakeQuestState* ADriftwakePlayerState::FindQuest(FName QuestId)
{
	EnsureQuestLog();
	return Quests.FindByPredicate([QuestId](const FDriftwakeQuestState& Q) { return Q.QuestId == QuestId; });
}

bool ADriftwakePlayerState::AcceptQuest(FName QuestId)
{
	if (!HasAuthority())
	{
		return false;
	}
	if (FDriftwakeQuestState* Q = FindQuest(QuestId))
	{
		Q->bAccepted = true;
		return true;
	}
	return false;
}

bool ADriftwakePlayerState::TurnInQuest(FName QuestId)
{
	if (!HasAuthority())
	{
		return false;
	}
	FDriftwakeQuestState* Q = FindQuest(QuestId);
	if (!Q || !Q->bAccepted || Q->bTurnedIn || Q->Progress < Q->Goal)
	{
		return false;
	}

	int32 Reward = 0;
	if (QuestId == TEXT("arm-up")) Reward = 40;
	else if (QuestId == TEXT("wafers")) Reward = 70;
	else if (QuestId == TEXT("raiders")) Reward = 85;
	else if (QuestId == TEXT("plates")) Reward = 65;
	else if (QuestId == TEXT("plot")) Reward = 55;
	else if (QuestId == TEXT("relic")) Reward = 120;
	else if (QuestId == TEXT("homestead")) Reward = 95;
	else if (QuestId == TEXT("ship")) Reward = 40;

	Q->bComplete = true;
	Q->bTurnedIn = true;
	AddCurrency(Reward);
	return true;
}

void ADriftwakePlayerState::NotifyQuestKill()
{
	if (!HasAuthority())
	{
		return;
	}
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("raiders")))
	{
		if (Q->bAccepted && !Q->bTurnedIn)
		{
			Q->Progress = FMath::Min(Q->Goal, Q->Progress + 1);
			Q->bComplete = Q->Progress >= Q->Goal;
		}
	}
}

void ADriftwakePlayerState::NotifyQuestItem(FName ItemId, int32 Quantity)
{
	(void)ItemId;
	(void)Quantity;
	if (!HasAuthority() || !Inventory)
	{
		return;
	}
	EnsureQuestLog();

	int32 Wafers = 0;
	int32 Plates = 0;
	bool bRelic = false;
	bool bGun = false;
	bool bArmor = false;
	for (const FDriftwakeItemStack& Stack : Inventory->DumpAllItems())
	{
		if (Stack.ItemId == TEXT("wafer")) Wafers += Stack.Quantity;
		if (Stack.ItemId == TEXT("plating")) Plates += Stack.Quantity;
		bRelic = bRelic || Stack.ItemId == TEXT("relic");
		bGun = bGun || Stack.ItemId.ToString().StartsWith(TEXT("gun-"));
		bArmor = bArmor || Stack.ItemId.ToString().StartsWith(TEXT("armor-"));
	}

	if (FDriftwakeQuestState* Q = FindQuest(TEXT("wafers")))
	{
		if (Q->bAccepted && !Q->bTurnedIn) { Q->Progress = FMath::Min(Q->Goal, Wafers); Q->bComplete = Q->Progress >= Q->Goal; }
	}
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("plates")))
	{
		if (Q->bAccepted && !Q->bTurnedIn) { Q->Progress = FMath::Min(Q->Goal, Plates); Q->bComplete = Q->Progress >= Q->Goal; }
	}
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("relic")))
	{
		if (Q->bAccepted && !Q->bTurnedIn && bRelic) { Q->Progress = Q->Goal; Q->bComplete = true; }
	}
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("arm-up")))
	{
		if (Q->bAccepted && !Q->bTurnedIn && bGun && bArmor) { Q->Progress = Q->Goal; Q->bComplete = true; }
	}
}

void ADriftwakePlayerState::NotifyQuestPlotClaimed()
{
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("plot")))
	{
		if (Q->bAccepted)
		{
			Q->Progress = Q->Goal;
			Q->bComplete = true;
		}
	}
}

void ADriftwakePlayerState::NotifyQuestShipBought()
{
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("ship")))
	{
		if (Q->bAccepted)
		{
			Q->Progress = Q->Goal;
			Q->bComplete = true;
		}
	}
}

void ADriftwakePlayerState::NotifyQuestRaidDefended()
{
	if (FDriftwakeQuestState* Q = FindQuest(TEXT("homestead")))
	{
		if (Q->bAccepted && IsHomeowner())
		{
			Q->Progress = Q->Goal;
			Q->bComplete = true;
		}
	}
}

void ADriftwakePlayerState::RefreshArmorFromInventory()
{
	if (!HasAuthority() || !AttributeSet || !Inventory)
	{
		return;
	}

	int32 BestBars = 0;
	auto Consider = [&](const FDriftwakeItemStack& Stack)
	{
		if (!Stack.IsValid())
		{
			return;
		}
		if (UDriftwakeGameInstance* GI = GetGameInstance<UDriftwakeGameInstance>())
		{
			if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
			{
				if (const FDriftwakeItemRow* Row = Catalog->FindItem(Stack.ItemId))
				{
					BestBars = FMath::Max(BestBars, Row->ShieldBars);
				}
			}
		}
	};

	for (const FDriftwakeItemStack& Stack : Inventory->GetBackpack())
	{
		Consider(Stack);
	}
	for (int32 i = 0; i < DriftwakeConstants::HotbarSize; ++i)
	{
		Consider(Inventory->GetHotbarSlot(i));
	}

	BestBars = FMath::Max(BestBars, ArmorRank);
	BestBars = FMath::Clamp(BestBars, 0, DriftwakeConstants::MaxShieldBars);
	const float OldMax = AttributeSet->GetMaxShield();
	AttributeSet->SetShieldTier(static_cast<float>(BestBars));
	AttributeSet->SetMaxShield(BestBars * DriftwakeConstants::ShieldPerBar);
	if (AttributeSet->GetMaxShield() > OldMax)
	{
		AttributeSet->SetShield(AttributeSet->GetShield() + (AttributeSet->GetMaxShield() - OldMax));
	}
	AttributeSet->SetShield(FMath::Min(AttributeSet->GetShield(), AttributeSet->GetMaxShield()));
}
