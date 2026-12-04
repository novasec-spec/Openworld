// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Events/NovaEventTypes.h"
#include "UObject/WeakObjectPtr.h"

/**
 * Engine-independent publish/subscribe bus keyed by hierarchical gameplay tags.
 *
 * - Broadcasting Nova.Event.Crime.Assault notifies listeners of that tag and of every parent tag
 *   (Nova.Event.Crime, Nova.Event). Parent events never reach child listeners.
 * - Listeners registered with an owner are dropped automatically once the owner is destroyed,
 *   so callbacks capturing the owner can never run against a dangling object.
 * - Listeners may add or remove listeners from inside a callback. Listeners added during a dispatch
 *   are not called for that same dispatch; listeners removed during a dispatch are not called afterwards.
 *
 * Not thread-safe: use from the game thread only.
 */
class NOVACORE_API FNovaEventBus
{
public:
	using FCallback = TFunction<void(const FNovaEvent&)>;

	/** Registers a callback. Owner may be null for listeners that manage their own lifetime. */
	FNovaEventListenerHandle Listen(FGameplayTag Channel, const UObject* Owner, FCallback Callback);

	/** Removes a listener and invalidates the handle. Safe to call with an invalid handle. */
	void Unlisten(FNovaEventListenerHandle& Handle);

	/** Dispatches an event. Returns the number of callbacks invoked. */
	int32 Broadcast(const FNovaEvent& Event);

	/** Number of live listeners registered directly on Channel (parents not included). */
	int32 NumListeners(FGameplayTag Channel) const;

	/** Removes every listener. */
	void Reset();

private:
	struct FListener
	{
		uint64 Id = 0;
		FCallback Callback;
		FWeakObjectPtr Owner;
		bool bHasOwner = false;

		bool IsStale() const { return bHasOwner && !Owner.IsValid(); }
	};

	bool IsListenerRegistered(FGameplayTag Channel, uint64 Id) const;

	TMap<FGameplayTag, TArray<FListener>> ListenersByChannel;
	uint64 NextId = 1;
};
