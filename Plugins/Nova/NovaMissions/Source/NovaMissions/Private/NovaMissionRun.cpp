// Copyright Nova City Project. All Rights Reserved.

#include "NovaMissionRun.h"

bool FNovaMissionRun::Start(const UNovaMissionDefinition* InDefinition)
{
	if (!InDefinition || InDefinition->Objectives.IsEmpty())
	{
		return false;
	}

	Definition = InDefinition;
	State = ENovaMissionState::Active;
	ObjectiveIndex = 0;
	ObjectiveCount = 0;
	CheckpointObjectiveIndex = 0;
	ObjectiveElapsed = 0.f;
	return true;
}

const FNovaObjectiveDefinition* FNovaMissionRun::GetCurrentObjective() const
{
	const UNovaMissionDefinition* Def = Definition.Get();
	return Def && Def->Objectives.IsValidIndex(ObjectiveIndex) ? &Def->Objectives[ObjectiveIndex] : nullptr;
}

bool FNovaMissionRun::EventMatches(const FNovaObjectiveDefinition& Objective, const FNovaEvent& Event)
{
	return Objective.CompletionEvent.IsValid() && Event.Channel.MatchesTag(Objective.CompletionEvent) &&
		   Event.Tags.HasAll(Objective.RequiredEventTags);
}

ENovaMissionUpdate FNovaMissionRun::HandleEvent(const FNovaEvent& Event)
{
	const UNovaMissionDefinition* Def = Definition.Get();
	if (State != ENovaMissionState::Active || !Def)
	{
		return ENovaMissionUpdate::None;
	}

	if (Event.Channel.MatchesAny(Def->FailEvents))
	{
		Fail();
		return ENovaMissionUpdate::MissionFailed;
	}

	const FNovaObjectiveDefinition* Objective = GetCurrentObjective();
	if (!Objective || !EventMatches(*Objective, Event))
	{
		return ENovaMissionUpdate::None;
	}

	++ObjectiveCount;
	if (ObjectiveCount < FMath::Max(1, Objective->RequiredCount))
	{
		return ENovaMissionUpdate::ObjectiveProgressed;
	}
	return CompleteCurrentObjective();
}

ENovaMissionUpdate FNovaMissionRun::CompleteCurrentObjective()
{
	const UNovaMissionDefinition* Def = Definition.Get();
	const FNovaObjectiveDefinition* Objective = GetCurrentObjective();
	if (!Def || !Objective)
	{
		return ENovaMissionUpdate::None;
	}

	if (Objective->bIsCheckpoint)
	{
		CheckpointObjectiveIndex = ObjectiveIndex + 1;
	}

	++ObjectiveIndex;
	ObjectiveCount = 0;
	ObjectiveElapsed = 0.f;

	if (ObjectiveIndex >= Def->Objectives.Num())
	{
		State = ENovaMissionState::Completed;
		return ENovaMissionUpdate::MissionCompleted;
	}
	return ENovaMissionUpdate::ObjectiveCompleted;
}

ENovaMissionUpdate FNovaMissionRun::Advance(float DeltaSeconds)
{
	const FNovaObjectiveDefinition* Objective = GetCurrentObjective();
	if (State != ENovaMissionState::Active || !Objective || DeltaSeconds <= 0.f)
	{
		return ENovaMissionUpdate::None;
	}

	ObjectiveElapsed += DeltaSeconds;
	if (Objective->TimeLimitSeconds > 0.f && ObjectiveElapsed >= Objective->TimeLimitSeconds)
	{
		Fail();
		return ENovaMissionUpdate::MissionFailed;
	}
	return ENovaMissionUpdate::None;
}

float FNovaMissionRun::GetObjectiveTimeRemaining() const
{
	const FNovaObjectiveDefinition* Objective = GetCurrentObjective();
	if (!Objective || Objective->TimeLimitSeconds <= 0.f)
	{
		return -1.f;
	}
	return FMath::Max(0.f, Objective->TimeLimitSeconds - ObjectiveElapsed);
}

void FNovaMissionRun::Fail()
{
	if (State == ENovaMissionState::Active)
	{
		State = ENovaMissionState::Failed;
	}
}

bool FNovaMissionRun::RestartFromCheckpoint()
{
	const UNovaMissionDefinition* Def = Definition.Get();
	if (!Def || (State != ENovaMissionState::Failed && State != ENovaMissionState::Active) ||
		!Def->Objectives.IsValidIndex(CheckpointObjectiveIndex))
	{
		return false;
	}

	State = ENovaMissionState::Active;
	ObjectiveIndex = CheckpointObjectiveIndex;
	ObjectiveCount = 0;
	ObjectiveElapsed = 0.f;
	return true;
}

FNovaMissionProgress FNovaMissionRun::GetProgress() const
{
	FNovaMissionProgress Progress;
	if (const UNovaMissionDefinition* Def = Definition.Get())
	{
		Progress.MissionId = Def->GetFName();
	}
	Progress.State = State;
	Progress.ObjectiveIndex = ObjectiveIndex;
	Progress.ObjectiveCount = ObjectiveCount;
	Progress.CheckpointObjectiveIndex = CheckpointObjectiveIndex;
	Progress.ObjectiveElapsedSeconds = ObjectiveElapsed;
	return Progress;
}

bool FNovaMissionRun::Restore(const UNovaMissionDefinition* InDefinition, const FNovaMissionProgress& Progress)
{
	if (!InDefinition || InDefinition->GetFName() != Progress.MissionId)
	{
		return false;
	}

	const int32 NumObjectives = InDefinition->Objectives.Num();
	const bool bFinished = Progress.State == ENovaMissionState::Completed;
	const bool bIndexValid =
		bFinished ? Progress.ObjectiveIndex == NumObjectives : InDefinition->Objectives.IsValidIndex(Progress.ObjectiveIndex);
	if (!bIndexValid || Progress.ObjectiveCount < 0 || Progress.CheckpointObjectiveIndex < 0 ||
		Progress.CheckpointObjectiveIndex > NumObjectives)
	{
		return false;
	}

	Definition = InDefinition;
	State = Progress.State;
	ObjectiveIndex = Progress.ObjectiveIndex;
	ObjectiveCount = Progress.ObjectiveCount;
	CheckpointObjectiveIndex = Progress.CheckpointObjectiveIndex;
	ObjectiveElapsed = FMath::Max(0.f, Progress.ObjectiveElapsedSeconds);
	return true;
}
