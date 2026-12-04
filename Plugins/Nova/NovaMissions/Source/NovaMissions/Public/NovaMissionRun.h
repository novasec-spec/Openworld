// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Events/NovaEventTypes.h"
#include "NovaMissionTypes.h"
#include "UObject/WeakObjectPtr.h"

/** What a call to FNovaMissionRun changed. */
enum class ENovaMissionUpdate : uint8
{
	None,
	ObjectiveProgressed,
	ObjectiveCompleted,
	MissionCompleted,
	MissionFailed
};

/**
 * Runs one mission definition: a pure state machine with no world dependency, unit-tested in isolation.
 * The definition is held weakly; if it is unloaded, the run stops reacting.
 */
class NOVAMISSIONS_API FNovaMissionRun
{
public:
	/** Starts from the first objective. Returns false for a null definition or one without objectives. */
	bool Start(const UNovaMissionDefinition* InDefinition);

	/** Feeds a gameplay event. Fail events are checked before objective progress. */
	ENovaMissionUpdate HandleEvent(const FNovaEvent& Event);

	/** Advances objective timers. */
	ENovaMissionUpdate Advance(float DeltaSeconds);

	void Fail();

	/** Re-activates a failed or active mission at its last checkpoint. */
	bool RestartFromCheckpoint();

	FNovaMissionProgress GetProgress() const;

	/** Restores saved progress. Fails if ids do not match or indices are out of range. */
	bool Restore(const UNovaMissionDefinition* InDefinition, const FNovaMissionProgress& Progress);

	ENovaMissionState GetState() const { return State; }
	bool IsActive() const { return State == ENovaMissionState::Active; }
	const UNovaMissionDefinition* GetDefinition() const { return Definition.Get(); }
	const FNovaObjectiveDefinition* GetCurrentObjective() const;
	int32 GetObjectiveIndex() const { return ObjectiveIndex; }
	int32 GetObjectiveCount() const { return ObjectiveCount; }
	float GetObjectiveTimeRemaining() const;

private:
	ENovaMissionUpdate CompleteCurrentObjective();
	static bool EventMatches(const FNovaObjectiveDefinition& Objective, const FNovaEvent& Event);

	TWeakObjectPtr<const UNovaMissionDefinition> Definition;
	ENovaMissionState State = ENovaMissionState::Inactive;
	int32 ObjectiveIndex = 0;
	int32 ObjectiveCount = 0;
	int32 CheckpointObjectiveIndex = 0;
	float ObjectiveElapsed = 0.f;
};
