// Copyright Nova City Project. All Rights Reserved.

#include "NovaGameplayTags.h"

namespace NovaTags
{
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event, "Nova.Event", "Root of all gameplay event bus channels.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Interaction, "Nova.Event.Interaction", "An actor interacted with an interactable.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime, "Nova.Event.Crime", "Root channel for crimes observed by the law system.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime_Assault, "Nova.Event.Crime.Assault", "Physical attack on a person.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime_VehicleTheft, "Nova.Event.Crime.VehicleTheft", "Vehicle taken without permission.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime_Trespass, "Nova.Event.Crime.Trespass", "Entered a restricted area.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(
	Event_Law_WantedLevelChanged, "Nova.Event.Law.WantedLevelChanged", "Wanted level changed. Magnitude = new star count.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission, "Nova.Event.Mission", "Root channel for mission lifecycle events.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission_Started, "Nova.Event.Mission.Started", "A mission started.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission_Completed, "Nova.Event.Mission.Completed", "A mission completed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission_Failed, "Nova.Event.Mission.Failed", "A mission failed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission_ObjectiveCompleted, "Nova.Event.Mission.ObjectiveCompleted", "A mission objective completed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(
	Event_Location_Entered, "Nova.Event.Location.Entered", "An actor entered a named location volume. Tags identify the location.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Item_Collected, "Nova.Event.Item.Collected", "An item was picked up. Tags identify the item.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Type_Main, "Nova.Mission.Type.Main", "Main story mission.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Type_Side, "Nova.Mission.Type.Side", "Side mission.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Type_Delivery, "Nova.Mission.Type.Delivery", "Delivery job.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Type_Driving, "Nova.Mission.Type.Driving", "Driving challenge.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(Mission_Type_Exploration, "Nova.Mission.Type.Exploration", "Exploration activity.");

UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Movement_Walking, "Nova.State.Movement.Walking", "Character is walking.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Movement_Running, "Nova.State.Movement.Running", "Character is running (default gait).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Movement_Sprinting, "Nova.State.Movement.Sprinting", "Character is sprinting.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Movement_Crouching, "Nova.State.Movement.Crouching", "Character is crouched.");
} // namespace NovaTags
