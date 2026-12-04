// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Events/NovaEventBus.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NovaEventSubsystem.generated.h"

DECLARE_DYNAMIC_DELEGATE_OneParam(FNovaEventDynamicDelegate, const FNovaEvent&, Event);

/**
 * Game-wide gameplay event bus. Systems communicate through events instead of direct references:
 * combat broadcasts Nova.Event.Crime.Assault, the law system listens on Nova.Event.Crime, and neither
 * module depends on the other.
 */
UCLASS()
class NOVACORE_API UNovaEventSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Returns the subsystem for the world of WorldContextObject, or null (e.g. in editor-only worlds). */
	static UNovaEventSubsystem* Get(const UObject* WorldContextObject);

	/** Broadcasts an event to every listener on its channel and the channel's parents. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Events")
	void BroadcastEvent(const FNovaEvent& Event);

	/** Blueprint listener. Automatically removed when the delegate's object is destroyed. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Events")
	FNovaEventListenerHandle ListenForEvent(FGameplayTag Channel, FNovaEventDynamicDelegate Callback);

	UFUNCTION(BlueprintCallable, Category = "Nova|Events")
	void StopListening(FNovaEventListenerHandle Handle);

	/** C++ listener. Pass the object the callback captures as Owner so it is removed with it. */
	FNovaEventListenerHandle ListenNative(FGameplayTag Channel, const UObject* Owner, FNovaEventBus::FCallback Callback);

	virtual void Deinitialize() override;

private:
	FNovaEventBus Bus;
};
