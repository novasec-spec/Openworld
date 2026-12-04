// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Events/NovaEventTypes.h"
#include "NovaMissionRun.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimerManager.h"
#include "NovaMissionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNovaMissionStateChanged, UNovaMissionDefinition*, Mission);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNovaObjectiveChanged, UNovaMissionDefinition*, Mission, int32, ObjectiveIndex);

/** Everything the mission system needs in a save game. */
USTRUCT(BlueprintType)
struct NOVAMISSIONS_API FNovaMissionSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	FNovaMissionProgress ActiveMission;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Mission")
	TArray<FName> CompletedMissionIds;
};

/**
 * Runs the active mission for the whole game session (survives level travel).
 *
 * Listens to every gameplay event (Nova.Event) and feeds it to the active run, ignoring the mission system's own
 * Nova.Event.Mission.* events. It re-broadcasts lifecycle changes as delegates (for UI) and as events (for other
 * systems). One mission is active at a time; parallel activities are planned for M6.
 */
UCLASS()
class NOVAMISSIONS_API UNovaMissionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts a mission, abandoning any active one. Returns false if the definition is invalid. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Missions")
	bool StartMission(UNovaMissionDefinition* Mission);

	UFUNCTION(BlueprintCallable, Category = "Nova|Missions")
	void AbandonMission();

	UFUNCTION(BlueprintCallable, Category = "Nova|Missions")
	bool RetryFromCheckpoint();

	UFUNCTION(BlueprintPure, Category = "Nova|Missions")
	UNovaMissionDefinition* GetActiveMission() const;

	UFUNCTION(BlueprintPure, Category = "Nova|Missions")
	ENovaMissionState GetActiveMissionState() const { return Run.GetState(); }

	UFUNCTION(BlueprintPure, Category = "Nova|Missions")
	FText GetCurrentObjectiveText() const;

	/** Seconds left on the current objective, or -1 when it has no time limit. */
	UFUNCTION(BlueprintPure, Category = "Nova|Missions")
	float GetObjectiveTimeRemaining() const { return Run.GetObjectiveTimeRemaining(); }

	UFUNCTION(BlueprintPure, Category = "Nova|Missions")
	bool IsMissionCompleted(FName MissionId) const { return CompletedMissionIds.Contains(MissionId); }

	UFUNCTION(BlueprintCallable, Category = "Nova|Missions|Save")
	FNovaMissionSaveData GetSaveData() const;

	/** Restores saved state. The active mission definition is loaded through the Asset Manager. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Missions|Save")
	bool RestoreSaveData(const FNovaMissionSaveData& Data);

	/** Feeds an event directly (used by tests and by systems that bypass the event bus). */
	void HandleGameplayEvent(const FNovaEvent& Event);

	UPROPERTY(BlueprintAssignable, Category = "Nova|Missions")
	FNovaMissionStateChanged OnMissionStarted;

	UPROPERTY(BlueprintAssignable, Category = "Nova|Missions")
	FNovaMissionStateChanged OnMissionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Nova|Missions")
	FNovaMissionStateChanged OnMissionFailed;

	UPROPERTY(BlueprintAssignable, Category = "Nova|Missions")
	FNovaObjectiveChanged OnObjectiveChanged;

	/** Seconds between objective timer updates. */
	static constexpr float TimerInterval = 0.25f;

private:
	void ApplyUpdate(ENovaMissionUpdate Update);
	void BroadcastMissionEvent(FGameplayTag Channel) const;
	void UpdateTimers();
	void StartTimer();
	void StopTimer();

	FNovaMissionRun Run;

	/** Keeps the active definition loaded while it runs. */
	UPROPERTY(Transient)
	TObjectPtr<UNovaMissionDefinition> ActiveDefinition;

	TSet<FName> CompletedMissionIds;
	FNovaEventListenerHandle EventListener;
	FTimerHandle TimerHandle;
};
