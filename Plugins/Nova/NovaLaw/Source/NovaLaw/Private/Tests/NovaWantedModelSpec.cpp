// Copyright Nova City Project. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "NovaGameplayTags.h"
#include "NovaLawSettings.h"
#include "NovaWantedModel.h"

BEGIN_DEFINE_SPEC(FNovaWantedModelSpec, "Nova.Law.WantedModel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

FNovaWantedModel Model;

static FNovaWantedRules MakeRules()
{
	FNovaWantedRules Rules;
	Rules.HeatPerStar = 100.f;
	Rules.MaxStars = 5;
	Rules.EvadeSecondsBase = 10.f;
	Rules.EvadeSecondsPerExtraStar = 5.f;
	Rules.DefaultCrimeHeat = 25.f;
	Rules.CrimeHeat.Add(NovaTags::Event_Crime, 30.f);
	Rules.CrimeHeat.Add(NovaTags::Event_Crime_Assault, 110.f);
	return Rules;
}

END_DEFINE_SPEC(FNovaWantedModelSpec)

void FNovaWantedModelSpec::Define()
{
	BeforeEach([this]() { Model = FNovaWantedModel(MakeRules()); });

	Describe("Heat and stars", [this]()
	{
		It("starts with no wanted level", [this]()
		{
			TestEqual(TEXT("Stars"), Model.GetStars(), 0);
			TestFalse(TEXT("Wanted"), Model.IsWanted());
			TestFalse(TEXT("Searching"), Model.IsSearching());
		});

		It("gives one star for a minor crime", [this]()
		{
			TestEqual(TEXT("Stars"), Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector(10.f, 0.f, 0.f)), 1);
			TestEqual(TEXT("Last known location"), Model.GetLastKnownLocation(), FVector(10.f, 0.f, 0.f));
		});

		It("uses the most specific configured crime tag, then parents, then the default", [this]()
		{
			TestEqual(TEXT("Exact tag"), Model.GetBaseHeat(NovaTags::Event_Crime_Assault), 110.f);
			TestEqual(TEXT("Parent tag"), Model.GetBaseHeat(NovaTags::Event_Crime_VehicleTheft), 30.f);
			TestEqual(TEXT("Unrelated tag uses default"), Model.GetBaseHeat(NovaTags::Event_Interaction), 25.f);
		});

		It("scales heat by severity and treats non-positive severity as 1", [this]()
		{
			Model.ReportCrime(NovaTags::Event_Crime_Assault, 2.f, FVector::ZeroVector);
			TestEqual(TEXT("Heat after severity 2"), Model.GetHeat(), 220.f);
			TestEqual(TEXT("Stars"), Model.GetStars(), 3);

			Model.Clear();
			Model.ReportCrime(NovaTags::Event_Crime_Assault, 0.f, FVector::ZeroVector);
			TestEqual(TEXT("Heat after severity 0"), Model.GetHeat(), 110.f);
		});

		It("counts exactly HeatPerStar as one star, not two", [this]()
		{
			FNovaWantedRules Rules = MakeRules();
			Rules.CrimeHeat.Add(NovaTags::Event_Crime_Trespass, 100.f);
			Model.SetRules(Rules);
			TestEqual(TEXT("Stars"), Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector::ZeroVector), 1);
		});

		It("never exceeds the maximum stars", [this]()
		{
			for (int32 Index = 0; Index < 20; ++Index)
			{
				Model.ReportCrime(NovaTags::Event_Crime_Assault, 3.f, FVector::ZeroVector);
			}
			TestEqual(TEXT("Stars"), Model.GetStars(), 5);
			TestEqual(TEXT("Heat capped"), Model.GetHeat(), 500.f);
		});
	});

	Describe("Evasion", [this]()
	{
		It("clears the wanted level after the evade duration out of sight", [this]()
		{
			Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector::ZeroVector); // 1 star -> 10 s
			TestEqual(TEXT("Evade duration"), Model.GetEvadeDuration(), 10.f);

			Model.Advance(4.f);
			TestTrue(TEXT("Searching while out of sight"), Model.IsSearching());
			TestEqual(TEXT("Progress"), Model.GetEvadeProgress(), 0.4f);
			TestEqual(TEXT("Still wanted"), Model.GetStars(), 1);

			Model.Advance(6.f);
			TestEqual(TEXT("Cleared"), Model.GetStars(), 0);
			TestEqual(TEXT("Heat reset"), Model.GetHeat(), 0.f);
		});

		It("takes longer to evade at higher wanted levels", [this]()
		{
			Model.ReportCrime(NovaTags::Event_Crime_Assault, 3.f, FVector::ZeroVector); // 330 heat -> 4 stars
			TestEqual(TEXT("Stars"), Model.GetStars(), 4);
			TestEqual(TEXT("Evade duration"), Model.GetEvadeDuration(), 25.f);
			Model.Advance(24.f);
			TestEqual(TEXT("Still wanted at 24 s"), Model.GetStars(), 4);
			Model.Advance(1.f);
			TestEqual(TEXT("Cleared at 25 s"), Model.GetStars(), 0);
		});

		It("resets evasion when the suspect is seen", [this]()
		{
			Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector::ZeroVector);
			Model.Advance(9.f);
			Model.ReportSeen(FVector(500.f, 0.f, 0.f));
			TestFalse(TEXT("Not searching while seen"), Model.IsSearching());
			TestEqual(TEXT("Last known location updated"), Model.GetLastKnownLocation(), FVector(500.f, 0.f, 0.f));
			Model.Advance(9.f);
			TestEqual(TEXT("Still wanted"), Model.GetStars(), 1);
		});

		It("resets evasion when a new crime is reported", [this]()
		{
			Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector::ZeroVector);
			Model.Advance(9.f);
			Model.ReportCrime(NovaTags::Event_Crime_Trespass, 1.f, FVector::ZeroVector);
			Model.Advance(9.f);
			TestEqual(TEXT("Still wanted"), Model.GetStars(), 1);
		});

		It("ignores sightings and time while not wanted", [this]()
		{
			Model.ReportSeen(FVector(1.f, 2.f, 3.f));
			Model.Advance(100.f);
			TestEqual(TEXT("Stars"), Model.GetStars(), 0);
			TestEqual(TEXT("Location untouched"), Model.GetLastKnownLocation(), FVector::ZeroVector);
		});
	});

	Describe("Project settings defaults", [this]()
	{
		It("rank assault above vehicle theft above trespass", [this]()
		{
			const FNovaWantedModel Defaults(GetDefault<UNovaLawSettings>()->WantedRules);
			const float Trespass = Defaults.GetBaseHeat(NovaTags::Event_Crime_Trespass);
			const float Theft = Defaults.GetBaseHeat(NovaTags::Event_Crime_VehicleTheft);
			const float Assault = Defaults.GetBaseHeat(NovaTags::Event_Crime_Assault);
			TestTrue(TEXT("Theft > Trespass"), Theft > Trespass);
			TestTrue(TEXT("Assault > Theft"), Assault > Theft);
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
