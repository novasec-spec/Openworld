// Copyright Nova City Project. All Rights Reserved.

#include "NovaLawSettings.h"

#include "NovaGameplayTags.h"

UNovaLawSettings::UNovaLawSettings()
{
	// Defaults; designers override in Project Settings (written to DefaultGame.ini).
	WantedRules.CrimeHeat.Add(NovaTags::Event_Crime_Trespass, 20.f);
	WantedRules.CrimeHeat.Add(NovaTags::Event_Crime_VehicleTheft, 60.f);
	WantedRules.CrimeHeat.Add(NovaTags::Event_Crime_Assault, 110.f);
}
