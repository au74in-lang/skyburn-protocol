// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** European single-zero roulette helpers. Payouts are "to 1"; CreditWin adds stake back. */
namespace HavenRouletteRules
{
	inline bool IsRed(int32 N)
	{
		static const int32 Reds[] = { 1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36 };
		for (const int32 Red : Reds)
		{
			if (Red == N)
			{
				return true;
			}
		}
		return false;
	}

	inline bool ParseInts(const FString& Body, TArray<int32>& Out)
	{
		TArray<FString> Parts;
		Body.ParseIntoArray(Parts, TEXT("_"), true);
		for (const FString& Part : Parts)
		{
			if (!Part.IsNumeric())
			{
				return false;
			}
			Out.Add(FCString::Atoi(*Part));
		}
		return Out.Num() > 0;
	}

	inline bool SpotWins(FName SpotId, int32 Winning)
	{
		const FString Id = SpotId.ToString();
		if (Id.StartsWith(TEXT("n")))
		{
			return FCString::Atoi(*Id.Mid(1)) == Winning;
		}
		if (Id == TEXT("red")) return Winning != 0 && IsRed(Winning);
		if (Id == TEXT("black")) return Winning != 0 && !IsRed(Winning);
		if (Id == TEXT("odd")) return Winning != 0 && (Winning % 2) == 1;
		if (Id == TEXT("even")) return Winning != 0 && (Winning % 2) == 0;
		if (Id == TEXT("low")) return Winning >= 1 && Winning <= 18;
		if (Id == TEXT("high")) return Winning >= 19 && Winning <= 36;
		if (Id == TEXT("dozen1")) return Winning >= 1 && Winning <= 12;
		if (Id == TEXT("dozen2")) return Winning >= 13 && Winning <= 24;
		if (Id == TEXT("dozen3")) return Winning >= 25 && Winning <= 36;
		if (Id == TEXT("col1")) return Winning > 0 && (Winning % 3) == 1;
		if (Id == TEXT("col2")) return Winning > 0 && (Winning % 3) == 2;
		if (Id == TEXT("col3")) return Winning > 0 && (Winning % 3) == 0;

		TArray<int32> Nums;
		FString Body = Id;
		if (Id.StartsWith(TEXT("split_")) || Id.StartsWith(TEXT("street_")) || Id.StartsWith(TEXT("corner_")) || Id.StartsWith(TEXT("six_")))
		{
			const int32 Underscore = Id.Find(TEXT("_"));
			Body = Id.Mid(Underscore + 1);
			if (!ParseInts(Body, Nums))
			{
				return false;
			}
			return Nums.Contains(Winning);
		}
		return false;
	}

	inline int32 OddsToOne(FName SpotId)
	{
		const FString Id = SpotId.ToString();
		if (Id.StartsWith(TEXT("n"))) return 35;
		if (Id.StartsWith(TEXT("split_"))) return 17;
		if (Id.StartsWith(TEXT("street_"))) return 11;
		if (Id.StartsWith(TEXT("corner_"))) return 8;
		if (Id.StartsWith(TEXT("six_"))) return 5;
		if (Id.StartsWith(TEXT("dozen")) || Id.StartsWith(TEXT("col"))) return 2;
		return 1;
	}

	inline int32 CreditOnWin(FName SpotId, int32 Amount)
	{
		return Amount * (OddsToOne(SpotId) + 1);
	}
}
