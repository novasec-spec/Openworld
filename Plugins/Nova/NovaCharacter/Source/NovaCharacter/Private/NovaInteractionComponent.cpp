// Copyright Nova City Project. All Rights Reserved.

#include "NovaInteractionComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Events/NovaEventSubsystem.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interaction/NovaInteractable.h"
#include "NovaGameplayTags.h"
#include "TimerManager.h"

UNovaInteractionComponent::UNovaInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNovaInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ScanTimer, this, &UNovaInteractionComponent::UpdateFocus, ScanInterval, true);
	}
}

void UNovaInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ScanTimer);
	}
	SetFocus(nullptr);
	Super::EndPlay(EndPlayReason);
}

bool UNovaInteractionComponent::ShouldScan() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled();
}

void UNovaInteractionComponent::UpdateFocus()
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor || !ShouldScan())
	{
		SetFocus(nullptr);
		return;
	}

	// View direction: the camera for players, the actor's eyes otherwise.
	FVector ViewLocation;
	FRotator ViewRotation;
	const APawn* Pawn = CastChecked<APawn>(OwnerActor);
	if (const AController* Controller = Pawn->GetController())
	{
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		OwnerActor->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDirection = ViewRotation.Vector();

	FVector EyeLocation;
	FRotator EyeRotation;
	OwnerActor->GetActorEyesViewPoint(EyeLocation, EyeRotation);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NovaInteractionScan), false, OwnerActor);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, OwnerActor->GetActorLocation(), FQuat::Identity, ObjectParams,
	                                FCollisionShape::MakeSphere(InteractionRadius), QueryParams);

	AActor* BestActor = nullptr;
	float BestScore = -FLT_MAX;
	TSet<const AActor*> Visited;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Visited.Contains(Candidate))
		{
			continue;
		}
		Visited.Add(Candidate);

		if (!Candidate->Implements<UNovaInteractable>() || !INovaInteractable::Execute_CanInteract(Candidate, OwnerActor))
		{
			continue;
		}

		const FVector CandidatePoint = Candidate->GetComponentsBoundingBox().GetCenter();
		const FVector ToCandidate = CandidatePoint - EyeLocation;
		const float Distance = ToCandidate.Size();
		const float FacingDot = FVector::DotProduct(ViewDirection, ToCandidate.GetSafeNormal());
		if (FacingDot < MinFacingDot || !HasLineOfSight(EyeLocation, Candidate, CandidatePoint))
		{
			continue;
		}

		// Prefer what the player looks at, then what is closest.
		const float Score = FacingDot - 0.5f * (Distance / InteractionRadius);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestActor = Candidate;
		}
	}

	SetFocus(BestActor);
}

bool UNovaInteractionComponent::HasLineOfSight(const FVector& From, AActor* Candidate, const FVector& CandidatePoint) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NovaInteractionLOS), false, GetOwner());
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, From, CandidatePoint, ECC_Visibility, Params);
	return !bBlocked || Hit.GetActor() == Candidate;
}

void UNovaInteractionComponent::SetFocus(AActor* NewFocus)
{
	if (FocusedActor.Get() == NewFocus)
	{
		return;
	}
	FocusedActor = NewFocus;
	OnFocusChanged.Broadcast(NewFocus);
}

bool UNovaInteractionComponent::TryInteract()
{
	AActor* Target = FocusedActor.Get();
	AActor* OwnerActor = GetOwner();
	if (!Target || !OwnerActor || !Target->Implements<UNovaInteractable>() || !INovaInteractable::Execute_CanInteract(Target, OwnerActor))
	{
		return false;
	}

	INovaInteractable::Execute_Interact(Target, OwnerActor);

	if (UNovaEventSubsystem* Events = UNovaEventSubsystem::Get(this))
	{
		FNovaEvent Event;
		Event.Channel = NovaTags::Event_Interaction;
		Event.Instigator = OwnerActor;
		Event.Target = Target;
		Event.Location = Target->GetActorLocation();
		Events->BroadcastEvent(Event);
	}
	return true;
}
