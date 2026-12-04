// Copyright Nova City Project. All Rights Reserved.

#include "NovaWantedModel.h"

FNovaWantedModel::FNovaWantedModel(const FNovaWantedRules& InRules) : Rules(InRules) {}

void FNovaWantedModel::SetRules(const FNovaWantedRules& InRules)
{
	Rules = InRules;
	Heat = FMath::Min(Heat, Rules.MaxStars * Rules.HeatPerStar);
	RecomputeStars();
}

float FNovaWantedModel::GetBaseHeat(FGameplayTag Crime) const
{
	// The most specific configured tag wins: Assault before Crime.
	for (FGameplayTag Tag = Crime; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		if (const float* Found = Rules.CrimeHeat.Find(Tag))
		{
			return *Found;
		}
	}
	return Rules.DefaultCrimeHeat;
}

int32 FNovaWantedModel::ReportCrime(FGameplayTag Crime, float Severity, const FVector& Location)
{
	const float Scale = Severity > 0.f ? Severity : 1.f;
	const float MaxHeat = Rules.MaxStars * FMath::Max(Rules.HeatPerStar, 1.f);
	Heat = FMath::Clamp(Heat + GetBaseHeat(Crime) * Scale, 0.f, MaxHeat);
	RecomputeStars();

	if (Stars > 0)
	{
		LastKnownLocation = Location;
		TimeOutOfSight = 0.f;
	}
	return Stars;
}

void FNovaWantedModel::ReportSeen(const FVector& Location)
{
	if (Stars > 0)
	{
		LastKnownLocation = Location;
		TimeOutOfSight = 0.f;
	}
}

void FNovaWantedModel::Advance(float DeltaSeconds)
{
	if (Stars <= 0 || DeltaSeconds <= 0.f)
	{
		return;
	}

	TimeOutOfSight += DeltaSeconds;
	if (TimeOutOfSight >= GetEvadeDuration())
	{
		Clear();
	}
}

void FNovaWantedModel::Clear()
{
	Heat = 0.f;
	Stars = 0;
	TimeOutOfSight = 0.f;
	LastKnownLocation = FVector::ZeroVector;
}

float FNovaWantedModel::GetEvadeDuration() const
{
	if (Stars <= 0)
	{
		return 0.f;
	}
	return Rules.EvadeSecondsBase + Rules.EvadeSecondsPerExtraStar * (Stars - 1);
}

float FNovaWantedModel::GetEvadeProgress() const
{
	const float Duration = GetEvadeDuration();
	return Duration > 0.f ? FMath::Clamp(TimeOutOfSight / Duration, 0.f, 1.f) : 0.f;
}

void FNovaWantedModel::RecomputeStars()
{
	const float PerStar = FMath::Max(Rules.HeatPerStar, 1.f);
	Stars = FMath::Clamp(FMath::CeilToInt(Heat / PerStar - UE_KINDA_SMALL_NUMBER), 0, Rules.MaxStars);
	if (Stars == 0)
	{
		Heat = 0.f;
		TimeOutOfSight = 0.f;
	}
}
