// Copyright Nova City Project. All Rights Reserved.

#include "Events/NovaEventBus.h"

#include "NovaLog.h"

FNovaEventListenerHandle FNovaEventBus::Listen(FGameplayTag Channel, const UObject* Owner, FCallback Callback)
{
	FNovaEventListenerHandle Handle;
	if (!Channel.IsValid() || !Callback)
	{
		UE_LOG(LogNova, Warning, TEXT("FNovaEventBus::Listen ignored: invalid channel or empty callback."));
		return Handle;
	}

	FListener& Listener = ListenersByChannel.FindOrAdd(Channel).AddDefaulted_GetRef();
	Listener.Id = NextId++;
	Listener.Callback = MoveTemp(Callback);
	Listener.Owner = Owner;
	Listener.bHasOwner = Owner != nullptr;

	Handle.Channel = Channel;
	Handle.Id = Listener.Id;
	return Handle;
}

void FNovaEventBus::Unlisten(FNovaEventListenerHandle& Handle)
{
	if (!Handle.IsValid())
	{
		return;
	}

	if (TArray<FListener>* Listeners = ListenersByChannel.Find(Handle.Channel))
	{
		const uint64 Id = Handle.Id;
		Listeners->RemoveAll([Id](const FListener& Listener) { return Listener.Id == Id; });
		if (Listeners->IsEmpty())
		{
			ListenersByChannel.Remove(Handle.Channel);
		}
	}

	Handle = FNovaEventListenerHandle();
}

int32 FNovaEventBus::Broadcast(const FNovaEvent& Event)
{
	if (!Event.Channel.IsValid())
	{
		UE_LOG(LogNova, Warning, TEXT("FNovaEventBus::Broadcast ignored: event has no channel."));
		return 0;
	}

	int32 NumInvoked = 0;
	for (FGameplayTag Tag = Event.Channel; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		TArray<FListener>* Listeners = ListenersByChannel.Find(Tag);
		if (!Listeners)
		{
			continue;
		}

		Listeners->RemoveAll([](const FListener& Listener) { return Listener.IsStale(); });
		if (Listeners->IsEmpty())
		{
			ListenersByChannel.Remove(Tag);
			continue;
		}

		// Snapshot: callbacks may add/remove listeners, which can reallocate the array or the map.
		const TArray<FListener> Snapshot = *Listeners;
		for (const FListener& Listener : Snapshot)
		{
			if (Listener.IsStale() || !IsListenerRegistered(Tag, Listener.Id))
			{
				continue;
			}
			Listener.Callback(Event);
			++NumInvoked;
		}
	}

	return NumInvoked;
}

int32 FNovaEventBus::NumListeners(FGameplayTag Channel) const
{
	const TArray<FListener>* Listeners = ListenersByChannel.Find(Channel);
	if (!Listeners)
	{
		return 0;
	}

	int32 Count = 0;
	for (const FListener& Listener : *Listeners)
	{
		Count += Listener.IsStale() ? 0 : 1;
	}
	return Count;
}

void FNovaEventBus::Reset()
{
	ListenersByChannel.Reset();
}

bool FNovaEventBus::IsListenerRegistered(FGameplayTag Channel, uint64 Id) const
{
	const TArray<FListener>* Listeners = ListenersByChannel.Find(Channel);
	return Listeners && Listeners->ContainsByPredicate([Id](const FListener& Listener) { return Listener.Id == Id; });
}
