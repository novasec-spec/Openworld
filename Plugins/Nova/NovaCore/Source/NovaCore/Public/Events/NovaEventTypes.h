// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NovaEventTypes.generated.h"

class AActor;

/**
 * A gameplay event broadcast on the Nova event bus.
 * Events are transient: the bus never stores them, so raw object pointers are only valid during dispatch.
 */
USTRUCT(BlueprintType)
struct NOVACORE_API FNovaEvent
{
	GENERATED_BODY()

	/** Channel the event is broadcast on, e.g. Nova.Event.Crime.Assault. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	FGameplayTag Channel;

	/** Actor that caused the event (the attacker, the interactor, ...). May be null. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	TObjectPtr<AActor> Instigator = nullptr;

	/** Actor the event happened to (the victim, the interactable, ...). May be null. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	TObjectPtr<AActor> Target = nullptr;

	/** World location of the event; used by systems such as witness perception. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	FVector Location = FVector::ZeroVector;

	/** Generic scalar (crime severity, damage, reward...). Meaning is defined per channel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	float Magnitude = 0.f;

	/** Additional descriptive tags. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Events")
	FGameplayTagContainer Tags;
};

/** Identifies a registered listener so it can be removed. */
USTRUCT(BlueprintType)
struct NOVACORE_API FNovaEventListenerHandle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Nova|Events")
	FGameplayTag Channel;

	uint64 Id = 0;

	bool IsValid() const { return Id != 0; }
};
