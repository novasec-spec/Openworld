// Copyright Nova City Project. All Rights Reserved.

#include "NovaWantedSubsystem.h"

#include "Engine/World.h"
#include "Events/NovaEventSubsystem.h"
#include "NovaGameplayTags.h"
#include "NovaLawSettings.h"
#include "NovaLog.h"
#include "TimerManager.h"

bool UNovaWantedSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Game and PIE worlds only; no wanted state in editor preview worlds.
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UNovaWantedSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UNovaLawSettings* Settings = GetDefault<UNovaLawSettings>();
	Model.SetRules(Settings->WantedRules);
	UpdateInterval = Settings->UpdateInterval;
}

void UNovaWantedSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UNovaEventSubsystem* Events = UNovaEventSubsystem::Get(&InWorld))
	{
		TWeakObjectPtr<UNovaWantedSubsystem> WeakThis(this);
		CrimeListener = Events->ListenNative(NovaTags::Event_Crime, this, [WeakThis](const FNovaEvent& Event)
		{
			if (UNovaWantedSubsystem* Self = WeakThis.Get())
			{
				Self->HandleCrimeEvent(Event);
			}
		});
	}
	else
	{
		UE_LOG(LogNova, Warning, TEXT("NovaWantedSubsystem: no event subsystem; crimes will not raise the wanted level."));
	}

	InWorld.GetTimerManager().SetTimer(UpdateTimer, this, &UNovaWantedSubsystem::UpdateEvasion, UpdateInterval, true);
}

void UNovaWantedSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
		if (UNovaEventSubsystem* Events = UNovaEventSubsystem::Get(World))
		{
			Events->StopListening(CrimeListener);
		}
	}
	CrimeListener = FNovaEventListenerHandle();
	Super::Deinitialize();
}

void UNovaWantedSubsystem::HandleCrimeEvent(const FNovaEvent& Event)
{
	// Crimes reach the wanted level only once reported (witness or police). Until witness AI exists (M4/M6),
	// every broadcast crime counts as reported.
	ReportCrime(Event.Channel, Event.Magnitude, Event.Location);
}

void UNovaWantedSubsystem::ReportCrime(FGameplayTag Crime, float Severity, FVector Location)
{
	const int32 OldStars = Model.GetStars();
	Model.ReportCrime(Crime, Severity, Location);
	UE_LOG(LogNova, Verbose, TEXT("Crime reported: %s (severity %.2f) -> %d star(s), heat %.1f"), *Crime.ToString(), Severity,
		Model.GetStars(), Model.GetHeat());
	NotifyIfChanged(OldStars);
}

void UNovaWantedSubsystem::ReportSuspectSeen(FVector Location)
{
	Model.ReportSeen(Location);
}

void UNovaWantedSubsystem::ClearWantedLevel()
{
	const int32 OldStars = Model.GetStars();
	Model.Clear();
	NotifyIfChanged(OldStars);
}

void UNovaWantedSubsystem::UpdateEvasion()
{
	if (!Model.IsWanted())
	{
		return;
	}
	const int32 OldStars = Model.GetStars();
	Model.Advance(UpdateInterval);
	NotifyIfChanged(OldStars);
}

void UNovaWantedSubsystem::NotifyIfChanged(int32 OldStars)
{
	const int32 NewStars = Model.GetStars();
	if (NewStars == OldStars)
	{
		return;
	}

	UE_LOG(LogNova, Log, TEXT("Wanted level %d -> %d"), OldStars, NewStars);
	OnWantedLevelChanged.Broadcast(OldStars, NewStars);

	if (UNovaEventSubsystem* Events = UNovaEventSubsystem::Get(this))
	{
		FNovaEvent Event;
		Event.Channel = NovaTags::Event_Law_WantedLevelChanged;
		Event.Magnitude = static_cast<float>(NewStars);
		Event.Location = Model.GetLastKnownLocation();
		Events->BroadcastEvent(Event);
	}
}
