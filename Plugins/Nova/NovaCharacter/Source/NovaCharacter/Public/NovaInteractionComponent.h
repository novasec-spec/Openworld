// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "NovaInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNovaInteractionFocusChanged, AActor*, NewFocus);

/**
 * Finds the best interactable near its owner and performs interactions.
 *
 * Scans on a timer (default 10 Hz) instead of ticking every frame, and only while the owner is a locally
 * controlled pawn. Candidates must implement INovaInteractable, report CanInteract, lie roughly in front of
 * the camera and be in line of sight. The HUD binds OnFocusChanged to show the prompt.
 */
UCLASS(ClassGroup = "Nova", meta = (BlueprintSpawnableComponent))
class NOVACHARACTER_API UNovaInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNovaInteractionComponent();

	/** Interacts with the focused actor. Returns true if an interaction happened. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintPure, Category = "Nova|Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	/** Runs one scan immediately (also used by automated tests). */
	UFUNCTION(BlueprintCallable, Category = "Nova|Interaction")
	void UpdateFocus();

	UPROPERTY(BlueprintAssignable, Category = "Nova|Interaction")
	FNovaInteractionFocusChanged OnFocusChanged;

	/** Search radius around the owner, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Interaction", meta = (ClampMin = "10"))
	float InteractionRadius = 200.f;

	/** Minimum dot product between the view direction and the direction to the candidate (0.3 ~ 72 degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Interaction", meta = (ClampMin = "-1", ClampMax = "1"))
	float MinFacingDot = 0.3f;

	/** Seconds between scans. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nova|Interaction", meta = (ClampMin = "0.02"))
	float ScanInterval = 0.1f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool ShouldScan() const;
	bool HasLineOfSight(const FVector& From, AActor* Candidate, const FVector& CandidatePoint) const;
	void SetFocus(AActor* NewFocus);

	TWeakObjectPtr<AActor> FocusedActor;
	FTimerHandle ScanTimer;
};
