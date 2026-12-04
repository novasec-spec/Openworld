// Copyright Nova City Project. All Rights Reserved.

#include "NovaMissionSubsystem.h"

#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Events/NovaEventSubsystem.h"
#include "NovaGameplayTags.h"
#include "NovaLog.h"

void UNovaMissionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The event bus lives in another game instance subsystem; make sure it exists first.
	Collection.InitializeDependency(UNovaEventSubsystem::StaticClass());
	Super::Initialize(Collection);

	if (UNovaEventSubsystem* Events = GetGameInstance()->GetSubsystem<UNovaEventSubsystem>())
	{
		TWeakObjectPtr<UNovaMissionSubsystem> WeakThis(this);
		EventListener = Events->ListenNative(NovaTags::Event, this, [WeakThis](const FNovaEvent& Event)
		{
			if (UNovaMissionSubsystem* Self = WeakThis.Get())
			{
				Self->HandleGameplayEvent(Event);
			}
		});
	}
}

void UNovaMissionSubsystem::Deinitialize()
{
	StopTimer();
	if (UNovaEventSubsystem* Events = GetGameInstance()->GetSubsystem<UNovaEventSubsystem>())
	{
		Events->StopListening(EventListener);
	}
	EventListener = FNovaEventListenerHandle();
	ActiveDefinition = nullptr;
	Super::Deinitialize();
}

bool UNovaMissionSubsystem::StartMission(UNovaMissionDefinition* Mission)
{
	if (Run.IsActive())
	{
		AbandonMission();
	}

	if (!Run.Start(Mission))
	{
		UE_LOG(LogNova, Warning, TEXT("StartMission: %s is null or has no objectives."), *GetNameSafe(Mission));
		return false;
	}

	ActiveDefinition = Mission;
	UE_LOG(LogNova, Log, TEXT("Mission started: %s"), *Mission->GetName());
	OnMissionStarted.Broadcast(Mission);
	OnObjectiveChanged.Broadcast(Mission, Run.GetObjectiveIndex());
	BroadcastMissionEvent(NovaTags::Event_Mission_Started);
	StartTimer();
	return true;
}

void UNovaMissionSubsystem::AbandonMission()
{
	if (!Run.IsActive())
	{
		return;
	}
	UE_LOG(LogNova, Log, TEXT("Mission abandoned: %s"), *GetNameSafe(ActiveDefinition));
	Run.Fail();
	ApplyUpdate(ENovaMissionUpdate::MissionFailed);
}

bool UNovaMissionSubsystem::RetryFromCheckpoint()
{
	if (!Run.RestartFromCheckpoint())
	{
		return false;
	}
	OnMissionStarted.Broadcast(ActiveDefinition);
	OnObjectiveChanged.Broadcast(ActiveDefinition, Run.GetObjectiveIndex());
	BroadcastMissionEvent(NovaTags::Event_Mission_Started);
	StartTimer();
	return true;
}

UNovaMissionDefinition* UNovaMissionSubsystem::GetActiveMission() const
{
	return Run.IsActive() ? ActiveDefinition.Get() : nullptr;
}

FText UNovaMissionSubsystem::GetCurrentObjectiveText() const
{
	const FNovaObjectiveDefinition* Objective = Run.IsActive() ? Run.GetCurrentObjective() : nullptr;
	return Objective ? Objective->Description : FText::GetEmpty();
}

void UNovaMissionSubsystem::HandleGameplayEvent(const FNovaEvent& Event)
{
	// Ignore our own lifecycle events to avoid feedback loops.
	if (Event.Channel.MatchesTag(NovaTags::Event_Mission))
	{
		return;
	}
	ApplyUpdate(Run.HandleEvent(Event));
}

void UNovaMissionSubsystem::ApplyUpdate(ENovaMissionUpdate Update)
{
	UNovaMissionDefinition* Mission = ActiveDefinition;
	switch (Update)
	{
		case ENovaMissionUpdate::ObjectiveProgressed:
			OnObjectiveChanged.Broadcast(Mission, Run.GetObjectiveIndex());
			break;

		case ENovaMissionUpdate::ObjectiveCompleted:
			OnObjectiveChanged.Broadcast(Mission, Run.GetObjectiveIndex());
			BroadcastMissionEvent(NovaTags::Event_Mission_ObjectiveCompleted);
			break;

		case ENovaMissionUpdate::MissionCompleted:
			StopTimer();
			if (Mission)
			{
				CompletedMissionIds.Add(Mission->GetFName());
				UE_LOG(LogNova, Log, TEXT("Mission completed: %s"), *Mission->GetName());
			}
			OnMissionCompleted.Broadcast(Mission);
			BroadcastMissionEvent(NovaTags::Event_Mission_Completed);
			break;

		case ENovaMissionUpdate::MissionFailed:
			StopTimer();
			UE_LOG(LogNova, Log, TEXT("Mission failed: %s"), *GetNameSafe(Mission));
			OnMissionFailed.Broadcast(Mission);
			BroadcastMissionEvent(NovaTags::Event_Mission_Failed);
			break;

		default:
			break;
	}
}

void UNovaMissionSubsystem::BroadcastMissionEvent(FGameplayTag Channel) const
{
	if (UNovaEventSubsystem* Events = GetGameInstance()->GetSubsystem<UNovaEventSubsystem>())
	{
		FNovaEvent Event;
		Event.Channel = Channel;
		Event.Magnitude = static_cast<float>(Run.GetObjectiveIndex());
		Events->BroadcastEvent(Event);
	}
}

void UNovaMissionSubsystem::StartTimer()
{
	GetGameInstance()->GetTimerManager().SetTimer(TimerHandle, this, &UNovaMissionSubsystem::UpdateTimers, TimerInterval, true);
}

void UNovaMissionSubsystem::StopTimer()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetTimerManager().ClearTimer(TimerHandle);
	}
}

void UNovaMissionSubsystem::UpdateTimers()
{
	ApplyUpdate(Run.Advance(TimerInterval));
}

FNovaMissionSaveData UNovaMissionSubsystem::GetSaveData() const
{
	FNovaMissionSaveData Data;
	if (Run.IsActive())
	{
		Data.ActiveMission = Run.GetProgress();
	}
	Data.CompletedMissionIds = CompletedMissionIds.Array();
	return Data;
}

bool UNovaMissionSubsystem::RestoreSaveData(const FNovaMissionSaveData& Data)
{
	StopTimer();
	Run = FNovaMissionRun();
	ActiveDefinition = nullptr;
	CompletedMissionIds.Reset();
	CompletedMissionIds.Append(Data.CompletedMissionIds);

	if (Data.ActiveMission.State != ENovaMissionState::Active || Data.ActiveMission.MissionId.IsNone())
	{
		return true;
	}

	UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
	if (!AssetManager)
	{
		UE_LOG(LogNova, Error, TEXT("RestoreSaveData: Asset Manager not initialised."));
		return false;
	}

	const FPrimaryAssetId AssetId(UNovaMissionDefinition::PrimaryAssetType, Data.ActiveMission.MissionId);
	const FSoftObjectPath Path = AssetManager->GetPrimaryAssetPath(AssetId);
	UNovaMissionDefinition* Mission = Cast<UNovaMissionDefinition>(Path.TryLoad());
	if (!Mission || !Run.Restore(Mission, Data.ActiveMission))
	{
		UE_LOG(LogNova, Error, TEXT("RestoreSaveData: could not restore mission %s."), *AssetId.ToString());
		Run = FNovaMissionRun();
		return false;
	}

	ActiveDefinition = Mission;
	OnMissionStarted.Broadcast(Mission);
	OnObjectiveChanged.Broadcast(Mission, Run.GetObjectiveIndex());
	StartTimer();
	return true;
}
