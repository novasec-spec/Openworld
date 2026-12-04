// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "NovaMissionTypes.generated.h"

UENUM(BlueprintType)
enum class ENovaMissionState : uint8
{
	Inactive,
	Active,
	Completed,
	Failed
};

/** One step of a mission. It completes after RequiredCount matching gameplay events. */
USTRUCT(BlueprintType)
struct NOVAMISSIONS_API FNovaObjectiveDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FName ObjectiveId;

	/** HUD text, e.g. "Deliver the package to the harbour office". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FText Description;

	/** Event channel that advances this objective. Child channels match (Nova.Event.Crime matches Assault). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective", meta = (Categories = "Nova.Event"))
	FGameplayTag CompletionEvent;

	/** The event must carry all of these tags, e.g. the location or item id. Empty = any event on the channel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FGameplayTagContainer RequiredEventTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective", meta = (ClampMin = "1"))
	int32 RequiredCount = 1;

	/** Seconds allowed for this objective; 0 = no limit. Running out fails the mission. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective", meta = (ClampMin = "0"))
	float TimeLimitSeconds = 0.f;

	/** When this objective completes, a mission retry restarts from the next objective. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	bool bIsCheckpoint = false;
};

/**
 * A mission authored as data (DA_Mission_<Name> in /Game/NovaCity/Missions). Its primary asset id is
 * NovaMission:<AssetName>, which is also the id stored in save games.
 */
UCLASS(BlueprintType)
class NOVAMISSIONS_API UNovaMissionDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(PrimaryAssetType, GetFName()); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission", meta = (Categories = "Nova.Mission.Type"))
	FGameplayTag MissionType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	TArray<FNovaObjectiveDefinition> Objectives;

	/** Any event on one of these channels fails the mission (e.g. the cargo vehicle being destroyed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission", meta = (Categories = "Nova.Event"))
	FGameplayTagContainer FailEvents;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Reward", meta = (ClampMin = "0"))
	int32 RewardMoney = 0;
};

/** Serializable progress of one mission. Stored in save games. */
USTRUCT(BlueprintType)
struct NOVAMISSIONS_API FNovaMissionProgress
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	FName MissionId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	ENovaMissionState State = ENovaMissionState::Inactive;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	int32 ObjectiveIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	int32 ObjectiveCount = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	int32 CheckpointObjectiveIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	float ObjectiveElapsedSeconds = 0.f;
};
