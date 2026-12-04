// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"

/**
 * Native gameplay tags shared across Nova City systems.
 * Tags are hierarchical: a listener on Nova.Event.Crime receives Nova.Event.Crime.Assault.
 * Add new tags here only when C++ needs them; designer-only tags belong in Config/Tags.
 */
namespace NovaTags
{
// Gameplay events (event bus channels)
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Interaction);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime_Assault);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime_VehicleTheft);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime_Trespass);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Law_WantedLevelChanged);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission_Started);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission_Completed);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission_Failed);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission_ObjectiveCompleted);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Location_Entered);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Item_Collected);

// Mission categories
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Type_Main);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Type_Side);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Type_Delivery);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Type_Driving);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Type_Exploration);

// Character movement states
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Movement_Walking);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Movement_Running);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Movement_Sprinting);
NOVACORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Movement_Crouching);
} // namespace NovaTags
