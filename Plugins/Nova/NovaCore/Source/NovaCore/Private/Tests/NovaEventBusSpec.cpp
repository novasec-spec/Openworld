// Copyright Nova City Project. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Events/NovaEventBus.h"
#include "Events/NovaEventSubsystem.h"
#include "NovaGameplayTags.h"
#include "UObject/Package.h"

BEGIN_DEFINE_SPEC(FNovaEventBusSpec, "Nova.Core.EventBus",
                  EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

FNovaEventBus Bus;

static FNovaEvent MakeEvent(FGameplayTag Channel)
{
	FNovaEvent Event;
	Event.Channel = Channel;
	return Event;
}

END_DEFINE_SPEC(FNovaEventBusSpec)

void FNovaEventBusSpec::Define()
{
	BeforeEach([this]() { Bus.Reset(); });
	AfterEach([this]() { Bus.Reset(); });

	Describe("Broadcast",
	         [this]()
	         {
		         It("delivers an event to a listener on the same channel",
		            [this]()
		            {
			            int32 Received = 0;
			            float Magnitude = 0.f;
			            Bus.Listen(NovaTags::Event_Crime_Assault, nullptr,
			                       [&](const FNovaEvent& Event)
			                       {
				                       ++Received;
				                       Magnitude = Event.Magnitude;
			                       });

			            FNovaEvent Event = MakeEvent(NovaTags::Event_Crime_Assault);
			            Event.Magnitude = 3.f;
			            TestEqual(TEXT("Invoked count"), Bus.Broadcast(Event), 1);
			            TestEqual(TEXT("Received"), Received, 1);
			            TestEqual(TEXT("Payload magnitude"), Magnitude, 3.f);
		            });

		         It("delivers child-channel events to parent-channel listeners",
		            [this]()
		            {
			            int32 CrimeCount = 0;
			            int32 RootCount = 0;
			            Bus.Listen(NovaTags::Event_Crime, nullptr, [&](const FNovaEvent&) { ++CrimeCount; });
			            Bus.Listen(NovaTags::Event, nullptr, [&](const FNovaEvent&) { ++RootCount; });

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Crime_VehicleTheft));
			            TestEqual(TEXT("Crime listener"), CrimeCount, 1);
			            TestEqual(TEXT("Root listener"), RootCount, 1);
		            });

		         It("does not deliver parent-channel events to child-channel listeners",
		            [this]()
		            {
			            int32 Received = 0;
			            Bus.Listen(NovaTags::Event_Crime_Assault, nullptr, [&](const FNovaEvent&) { ++Received; });
			            Bus.Broadcast(MakeEvent(NovaTags::Event_Crime));
			            TestEqual(TEXT("Received"), Received, 0);
		            });

		         It("does not deliver to sibling channels",
		            [this]()
		            {
			            int32 Received = 0;
			            Bus.Listen(NovaTags::Event_Mission_Completed, nullptr, [&](const FNovaEvent&) { ++Received; });
			            Bus.Broadcast(MakeEvent(NovaTags::Event_Mission_Failed));
			            TestEqual(TEXT("Received"), Received, 0);
		            });

		         It("ignores events without a channel",
		            [this]()
		            {
			            AddExpectedError(TEXT("event has no channel"), EAutomationExpectedErrorFlags::Contains, 1);
			            TestEqual(TEXT("Invoked count"), Bus.Broadcast(FNovaEvent()), 0);
		            });
	         });

	Describe("Listener registration",
	         [this]()
	         {
		         It("rejects an invalid channel",
		            [this]()
		            {
			            AddExpectedError(TEXT("invalid channel"), EAutomationExpectedErrorFlags::Contains, 1);
			            const FNovaEventListenerHandle Handle = Bus.Listen(FGameplayTag(), nullptr, [](const FNovaEvent&) {});
			            TestFalse(TEXT("Handle valid"), Handle.IsValid());
		            });

		         It("stops delivering after Unlisten and invalidates the handle",
		            [this]()
		            {
			            int32 Received = 0;
			            FNovaEventListenerHandle Handle =
			                Bus.Listen(NovaTags::Event_Interaction, nullptr, [&](const FNovaEvent&) { ++Received; });
			            TestTrue(TEXT("Handle valid"), Handle.IsValid());
			            TestEqual(TEXT("Listener count"), Bus.NumListeners(NovaTags::Event_Interaction), 1);

			            Bus.Unlisten(Handle);
			            TestFalse(TEXT("Handle invalidated"), Handle.IsValid());
			            TestEqual(TEXT("Listener count"), Bus.NumListeners(NovaTags::Event_Interaction), 0);

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Received"), Received, 0);
		            });

		         It("drops listeners whose owner has been destroyed",
		            [this]()
		            {
			            UNovaEventSubsystem* Owner = NewObject<UNovaEventSubsystem>(GetTransientPackage());
			            int32 Received = 0;
			            Bus.Listen(NovaTags::Event_Interaction, Owner, [&](const FNovaEvent&) { ++Received; });

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Received while owner alive"), Received, 1);

			            Owner->MarkAsGarbage();
			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Received after owner destroyed"), Received, 1);
			            TestEqual(TEXT("Listener count"), Bus.NumListeners(NovaTags::Event_Interaction), 0);
		            });
	         });

	Describe("Re-entrancy",
	         [this]()
	         {
		         It("allows a listener to remove itself during dispatch",
		            [this]()
		            {
			            int32 Received = 0;
			            FNovaEventListenerHandle Handle;
			            Handle = Bus.Listen(NovaTags::Event_Interaction, nullptr,
			                                [&](const FNovaEvent&)
			                                {
				                                ++Received;
				                                Bus.Unlisten(Handle);
			                                });

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Received"), Received, 1);
		            });

		         It("does not call a listener removed earlier in the same dispatch",
		            [this]()
		            {
			            int32 SecondReceived = 0;
			            FNovaEventListenerHandle SecondHandle;
			            Bus.Listen(NovaTags::Event_Interaction, nullptr, [&](const FNovaEvent&) { Bus.Unlisten(SecondHandle); });
			            SecondHandle = Bus.Listen(NovaTags::Event_Interaction, nullptr, [&](const FNovaEvent&) { ++SecondReceived; });

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Second listener calls"), SecondReceived, 0);
		            });

		         It("does not call a listener added during the same dispatch",
		            [this]()
		            {
			            int32 LateReceived = 0;
			            bool bAdded = false;
			            Bus.Listen(NovaTags::Event_Interaction, nullptr,
			                       [&](const FNovaEvent&)
			                       {
				                       if (!bAdded)
				                       {
					                       bAdded = true;
					                       Bus.Listen(NovaTags::Event_Interaction, nullptr, [&](const FNovaEvent&) { ++LateReceived; });
				                       }
			                       });

			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Late listener after first dispatch"), LateReceived, 0);
			            Bus.Broadcast(MakeEvent(NovaTags::Event_Interaction));
			            TestEqual(TEXT("Late listener after second dispatch"), LateReceived, 1);
		            });
	         });
}

#endif // WITH_DEV_AUTOMATION_TESTS
