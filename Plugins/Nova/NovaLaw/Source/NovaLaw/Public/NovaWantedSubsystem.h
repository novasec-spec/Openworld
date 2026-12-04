// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Events/NovaEventTypes.h"
#include "NovaWantedModel.h"
#include "Subsystems/WorldSubsystem.h"
#include "NovaWantedSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNovaWantedLevelChanged, int32, OldStars, int32, NewStars);

/**
 * Owns the player's wanted state for a game world.
 *
 * Input comes from real gameplay: it listens on Nova.Event.Crime for crime reports (from witnesses or police;
 * the reporting AI arrives in M4/M6), and police perception calls ReportSuspectSeen. Evasion advances on a
 * timer at UpdateInterval, not on Tick. Each change is broadcast as OnWantedLevelChanged and as the event
 * Nova.Event.Law.WantedLevelChanged, for the HUD, music and police dispatch.
 */
UCLASS()
class NOVALAW_API UNovaWantedSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Nova|Law")
	void ReportCrime(FGameplayTag Crime, float Severity, FVector Location);

	/** Called by police perception while the suspect is visible. */
	UFUNCTION(BlueprintCallable, Category = "Nova|Law")
	void ReportSuspectSeen(FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Nova|Law")
	void ClearWantedLevel();

	UFUNCTION(BlueprintPure, Category = "Nova|Law")
	int32 GetWantedStars() const { return Model.GetStars(); }

	UFUNCTION(BlueprintPure, Category = "Nova|Law")
	bool IsSearching() const { return Model.IsSearching(); }

	UFUNCTION(BlueprintPure, Category = "Nova|Law")
	float GetEvadeProgress() const { return Model.GetEvadeProgress(); }

	UFUNCTION(BlueprintPure, Category = "Nova|Law")
	FVector GetLastKnownLocation() const { return Model.GetLastKnownLocation(); }

	UPROPERTY(BlueprintAssignable, Category = "Nova|Law")
	FNovaWantedLevelChanged OnWantedLevelChanged;

	const FNovaWantedModel& GetModel() const { return Model; }

private:
	void HandleCrimeEvent(const FNovaEvent& Event);
	void UpdateEvasion();
	void NotifyIfChanged(int32 OldStars);

	FNovaWantedModel Model;
	FNovaEventListenerHandle CrimeListener;
	FTimerHandle UpdateTimer;
	float UpdateInterval = 0.25f;
};
