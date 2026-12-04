// Copyright Nova City Project. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "NativeGameplayTags.h"
#include "NovaGameplayTags.h"
#include "NovaMissionRun.h"
#include "UObject/Package.h"

namespace NovaMissionTest
{
UE_DEFINE_GAMEPLAY_TAG_STATIC(Location_Harbour, "Nova.Test.Location.Harbour");
UE_DEFINE_GAMEPLAY_TAG_STATIC(Location_Market, "Nova.Test.Location.Market");
} // namespace NovaMissionTest

BEGIN_DEFINE_SPEC(FNovaMissionRunSpec, "Nova.Missions.Run",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

UNovaMissionDefinition* Mission = nullptr;
FNovaMissionRun Run;

static FNovaObjectiveDefinition MakeObjective(FName Id, FGameplayTag Channel, int32 Count = 1, bool bCheckpoint = false)
{
	FNovaObjectiveDefinition Objective;
	Objective.ObjectiveId = Id;
	Objective.CompletionEvent = Channel;
	Objective.RequiredCount = Count;
	Objective.bIsCheckpoint = bCheckpoint;
	return Objective;
}

static FNovaEvent MakeEvent(FGameplayTag Channel, FGameplayTag ExtraTag = FGameplayTag())
{
	FNovaEvent Event;
	Event.Channel = Channel;
	if (ExtraTag.IsValid())
	{
		Event.Tags.AddTag(ExtraTag);
	}
	return Event;
}

END_DEFINE_SPEC(FNovaMissionRunSpec)

void FNovaMissionRunSpec::Define()
{
	BeforeEach([this]()
	{
		// Delivery job: collect 3 packages (checkpoint), reach the harbour within 60 s, then talk to the client.
		Mission = NewObject<UNovaMissionDefinition>(GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), UNovaMissionDefinition::StaticClass(), TEXT("DA_Mission_Test")));
		Mission->MissionType = NovaTags::Mission_Type_Delivery;
		Mission->Objectives.Add(MakeObjective(TEXT("Collect"), NovaTags::Event_Item_Collected, 3, true));
		FNovaObjectiveDefinition Reach = MakeObjective(TEXT("Reach"), NovaTags::Event_Location_Entered);
		Reach.RequiredEventTags.AddTag(NovaMissionTest::Location_Harbour);
		Reach.TimeLimitSeconds = 60.f;
		Mission->Objectives.Add(Reach);
		Mission->Objectives.Add(MakeObjective(TEXT("Talk"), NovaTags::Event_Interaction));
		Mission->FailEvents.AddTag(NovaTags::Event_Crime);
		Run = FNovaMissionRun();
	});

	Describe("Start", [this]()
	{
		It("rejects a null mission and a mission without objectives", [this]()
		{
			TestFalse(TEXT("Null"), Run.Start(nullptr));
			Mission->Objectives.Reset();
			TestFalse(TEXT("Empty"), Run.Start(Mission));
			TestTrue(TEXT("Still inactive"), Run.GetState() == ENovaMissionState::Inactive);
		});

		It("activates at the first objective", [this]()
		{
			TestTrue(TEXT("Started"), Run.Start(Mission));
			TestTrue(TEXT("Active"), Run.IsActive());
			TestEqual(TEXT("Objective index"), Run.GetObjectiveIndex(), 0);
		});
	});

	Describe("Objectives", [this]()
	{
		It("progresses a counted objective and completes it on the last event", [this]()
		{
			Run.Start(Mission);
			TestTrue(TEXT("1/3"), Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected)) == ENovaMissionUpdate::ObjectiveProgressed);
			TestTrue(TEXT("2/3"), Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected)) == ENovaMissionUpdate::ObjectiveProgressed);
			TestTrue(TEXT("3/3"), Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected)) == ENovaMissionUpdate::ObjectiveCompleted);
			TestEqual(TEXT("Next objective"), Run.GetObjectiveIndex(), 1);
			TestEqual(TEXT("Count reset"), Run.GetObjectiveCount(), 0);
		});

		It("ignores events on other channels", [this]()
		{
			Run.Start(Mission);
			TestTrue(TEXT("Unrelated"), Run.HandleEvent(MakeEvent(NovaTags::Event_Interaction)) == ENovaMissionUpdate::None);
			TestEqual(TEXT("Count"), Run.GetObjectiveCount(), 0);
		});

		It("requires the objective's event tags", [this]()
		{
			Run.Start(Mission);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			}
			TestTrue(TEXT("Wrong location"),
				Run.HandleEvent(MakeEvent(NovaTags::Event_Location_Entered, NovaMissionTest::Location_Market)) == ENovaMissionUpdate::None);
			TestTrue(TEXT("Right location"), Run.HandleEvent(MakeEvent(NovaTags::Event_Location_Entered,
												 NovaMissionTest::Location_Harbour)) == ENovaMissionUpdate::ObjectiveCompleted);
		});

		It("completes the mission after the last objective and then ignores events", [this]()
		{
			Run.Start(Mission);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			}
			Run.HandleEvent(MakeEvent(NovaTags::Event_Location_Entered, NovaMissionTest::Location_Harbour));
			TestTrue(TEXT("Completed"), Run.HandleEvent(MakeEvent(NovaTags::Event_Interaction)) == ENovaMissionUpdate::MissionCompleted);
			TestTrue(TEXT("State"), Run.GetState() == ENovaMissionState::Completed);
			TestTrue(TEXT("Ignored after completion"), Run.HandleEvent(MakeEvent(NovaTags::Event_Interaction)) == ENovaMissionUpdate::None);
		});
	});

	Describe("Failure and checkpoints", [this]()
	{
		It("fails on a fail event, including child channels", [this]()
		{
			Run.Start(Mission);
			TestTrue(TEXT("Failed"), Run.HandleEvent(MakeEvent(NovaTags::Event_Crime_Assault)) == ENovaMissionUpdate::MissionFailed);
			TestTrue(TEXT("State"), Run.GetState() == ENovaMissionState::Failed);
			TestTrue(TEXT("Ignored after failure"), Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected)) == ENovaMissionUpdate::None);
		});

		It("fails when an objective's time limit runs out", [this]()
		{
			Run.Start(Mission);
			TestEqual(TEXT("No limit on objective 0"), Run.GetObjectiveTimeRemaining(), -1.f);
			TestTrue(TEXT("Untimed objective never expires"), Run.Advance(1000.f) == ENovaMissionUpdate::None);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			}
			TestTrue(TEXT("Within limit"), Run.Advance(59.f) == ENovaMissionUpdate::None);
			TestEqual(TEXT("Time remaining"), Run.GetObjectiveTimeRemaining(), 1.f);
			TestTrue(TEXT("Expired"), Run.Advance(1.f) == ENovaMissionUpdate::MissionFailed);
		});

		It("retries from the objective after the last checkpoint", [this]()
		{
			Run.Start(Mission);
			Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			Run.Fail();
			TestTrue(TEXT("Retry before checkpoint"), Run.RestartFromCheckpoint());
			TestEqual(TEXT("Back to objective 0"), Run.GetObjectiveIndex(), 0);
			TestEqual(TEXT("Count reset"), Run.GetObjectiveCount(), 0);

			for (int32 Index = 0; Index < 3; ++Index)
			{
				Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			}
			Run.Advance(60.f); // time out on objective 1
			TestTrue(TEXT("Failed"), Run.GetState() == ENovaMissionState::Failed);
			TestTrue(TEXT("Retry after checkpoint"), Run.RestartFromCheckpoint());
			TestEqual(TEXT("Resumes at objective 1"), Run.GetObjectiveIndex(), 1);
			TestEqual(TEXT("Timer reset"), Run.GetObjectiveTimeRemaining(), 60.f);
		});
	});

	Describe("Save state", [this]()
	{
		It("round-trips progress into a new run", [this]()
		{
			Run.Start(Mission);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Run.HandleEvent(MakeEvent(NovaTags::Event_Item_Collected));
			}
			Run.Advance(20.f);
			const FNovaMissionProgress Saved = Run.GetProgress();

			FNovaMissionRun Loaded;
			TestTrue(TEXT("Restored"), Loaded.Restore(Mission, Saved));
			TestEqual(TEXT("Objective index"), Loaded.GetObjectiveIndex(), 1);
			TestEqual(TEXT("Time remaining"), Loaded.GetObjectiveTimeRemaining(), 40.f);
			TestTrue(TEXT("Active"), Loaded.IsActive());
			TestTrue(TEXT("Loaded run continues"), Loaded.HandleEvent(MakeEvent(NovaTags::Event_Location_Entered,
													   NovaMissionTest::Location_Harbour)) == ENovaMissionUpdate::ObjectiveCompleted);
		});

		It("rejects progress for a different mission or an invalid index", [this]()
		{
			Run.Start(Mission);
			FNovaMissionProgress Saved = Run.GetProgress();

			FNovaMissionRun Loaded;
			FNovaMissionProgress WrongId = Saved;
			WrongId.MissionId = TEXT("DA_Mission_Other");
			TestFalse(TEXT("Wrong id"), Loaded.Restore(Mission, WrongId));

			FNovaMissionProgress BadIndex = Saved;
			BadIndex.ObjectiveIndex = 7;
			TestFalse(TEXT("Bad index"), Loaded.Restore(Mission, BadIndex));
			TestTrue(TEXT("Loaded run untouched"), Loaded.GetState() == ENovaMissionState::Inactive);
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
