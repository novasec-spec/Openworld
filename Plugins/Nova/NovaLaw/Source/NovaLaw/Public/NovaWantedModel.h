// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NovaWantedModel.generated.h"

/** Tunable rules for the wanted level. Edited in Project Settings > Nova City > Law. */
USTRUCT(BlueprintType)
struct NOVALAW_API FNovaWantedRules
{
	GENERATED_BODY()

	/** Heat needed per star. Stars = ceil(Heat / HeatPerStar). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted", meta = (ClampMin = "1"))
	float HeatPerStar = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted", meta = (ClampMin = "1", ClampMax = "10"))
	int32 MaxStars = 5;

	/** Seconds out of police sight needed to lose a 1-star wanted level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted|Evasion", meta = (ClampMin = "0"))
	float EvadeSecondsBase = 12.f;

	/** Extra seconds out of sight per additional star. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted|Evasion", meta = (ClampMin = "0"))
	float EvadeSecondsPerExtraStar = 8.f;

	/** Heat for a reported crime with no entry in CrimeHeat (after checking parent tags). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted|Crimes", meta = (ClampMin = "0"))
	float DefaultCrimeHeat = 25.f;

	/** Heat per crime type. A tag matches itself and its children (Nova.Event.Crime covers all crimes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted|Crimes", meta = (Categories = "Nova.Event.Crime"))
	TMap<FGameplayTag, float> CrimeHeat;
};

/**
 * Pure wanted-level state machine with no world or actor dependencies, so it is fully unit-tested.
 *
 *  - Reported crimes add heat; heat maps to stars, which never exceed MaxStars.
 *  - While wanted, time out of police sight accumulates. Being seen, or a new crime report, resets it.
 *  - After EvadeSeconds(stars) out of sight, the wanted level clears completely.
 *  - "Searching" means wanted but not currently seen: police converge on the last known location.
 */
class NOVALAW_API FNovaWantedModel
{
public:
	explicit FNovaWantedModel(const FNovaWantedRules& InRules = FNovaWantedRules());

	void SetRules(const FNovaWantedRules& InRules);
	const FNovaWantedRules& GetRules() const { return Rules; }

	/** A crime was reported (witnessed or seen by police). Severity scales heat; <= 0 counts as 1. Returns stars. */
	int32 ReportCrime(FGameplayTag Crime, float Severity, const FVector& Location);

	/** Police currently see the suspect. */
	void ReportSeen(const FVector& Location);

	/** Advances evasion by DeltaSeconds of the suspect being out of sight. */
	void Advance(float DeltaSeconds);

	/** Clears all heat and state (arrest, death, cheat, mission reset). */
	void Clear();

	int32 GetStars() const { return Stars; }
	float GetHeat() const { return Heat; }
	bool IsWanted() const { return Stars > 0; }
	bool IsSearching() const { return Stars > 0 && TimeOutOfSight > 0.f; }
	FVector GetLastKnownLocation() const { return LastKnownLocation; }

	/** Seconds out of sight required to clear the current level. */
	float GetEvadeDuration() const;

	/** 0..1 progress toward losing the wanted level. */
	float GetEvadeProgress() const;

	/** Heat a crime of this type adds at severity 1. */
	float GetBaseHeat(FGameplayTag Crime) const;

private:
	void RecomputeStars();

	FNovaWantedRules Rules;
	float Heat = 0.f;
	int32 Stars = 0;
	float TimeOutOfSight = 0.f;
	FVector LastKnownLocation = FVector::ZeroVector;
};
