// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NovaInteractable.generated.h"

class AActor;

UINTERFACE(MinimalAPI, Blueprintable)
class UNovaInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by anything the player can interact with: doors, vehicles, NPCs, pickups, mission givers.
 * Lives in NovaCore so every gameplay module can implement it without depending on the character module.
 * Always call through the Execute_ wrappers so Blueprint implementations work.
 */
class NOVACORE_API INovaInteractable
{
	GENERATED_BODY()

public:
	/** Whether Interactor may interact right now (locked door, occupied vehicle...). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Nova|Interaction")
	bool CanInteract(AActor* Interactor) const;

	/** Performs the interaction. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Nova|Interaction")
	void Interact(AActor* Interactor);

	/** Short, localisable prompt shown in the HUD, e.g. "Open door". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Nova|Interaction")
	FText GetInteractionPrompt() const;

	virtual bool CanInteract_Implementation(AActor* Interactor) const { return true; }
	virtual void Interact_Implementation(AActor* Interactor) {}
	virtual FText GetInteractionPrompt_Implementation() const { return FText::GetEmpty(); }
};
