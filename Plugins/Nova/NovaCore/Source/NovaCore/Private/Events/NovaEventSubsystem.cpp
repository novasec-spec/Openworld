// Copyright Nova City Project. All Rights Reserved.

#include "Events/NovaEventSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UNovaEventSubsystem* UNovaEventSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject || !GEngine)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UNovaEventSubsystem>() : nullptr;
}

void UNovaEventSubsystem::BroadcastEvent(const FNovaEvent& Event)
{
	Bus.Broadcast(Event);
}

FNovaEventListenerHandle UNovaEventSubsystem::ListenForEvent(FGameplayTag Channel, FNovaEventDynamicDelegate Callback)
{
	if (!Callback.IsBound())
	{
		return FNovaEventListenerHandle();
	}

	const UObject* Owner = Callback.GetUObject();
	return Bus.Listen(Channel, Owner, [Callback](const FNovaEvent& Event) { Callback.ExecuteIfBound(Event); });
}

void UNovaEventSubsystem::StopListening(FNovaEventListenerHandle Handle)
{
	Bus.Unlisten(Handle);
}

FNovaEventListenerHandle UNovaEventSubsystem::ListenNative(FGameplayTag Channel, const UObject* Owner, FNovaEventBus::FCallback Callback)
{
	return Bus.Listen(Channel, Owner, MoveTemp(Callback));
}

void UNovaEventSubsystem::Deinitialize()
{
	Bus.Reset();
	Super::Deinitialize();
}
