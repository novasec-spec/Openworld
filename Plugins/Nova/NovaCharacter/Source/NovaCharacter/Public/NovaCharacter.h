// Copyright Nova City Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "NovaCharacter.generated.h"

class UCameraComponent;
class UNovaInputConfig;
class UNovaInteractionComponent;
class USpringArmComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class ENovaGait : uint8
{
	Walk,
	Run,
	Sprint
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNovaGaitChanged, ENovaGait, NewGait);

/**
 * Third-person player character.
 *
 * Owns the camera rig, locomotion gaits (walk / run / sprint, crouch, jump) and input binding.
 * Visuals are intentionally not set in C++: a Blueprint child (BP_NovaPlayer) assigns the skeletal mesh and
 * Animation Blueprint, so art can iterate without recompiling. Actor Tick is disabled; movement runs in
 * UCharacterMovementComponent and gait changes are event-driven.
 */
UCLASS(Blueprintable)
class NOVACHARACTER_API ANovaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANovaCharacter();

	UFUNCTION(BlueprintPure, Category = "Nova|Movement")
	ENovaGait GetGait() const { return Gait; }

	/** Movement state as a gameplay tag, for animation and AI queries. */
	UFUNCTION(BlueprintPure, Category = "Nova|Movement")
	FGameplayTag GetMovementStateTag() const;

	UFUNCTION(BlueprintCallable, Category = "Nova|Movement")
	void StartSprint();

	UFUNCTION(BlueprintCallable, Category = "Nova|Movement")
	void StopSprint();

	UFUNCTION(BlueprintCallable, Category = "Nova|Movement")
	void ToggleWalk();

	UFUNCTION(BlueprintCallable, Category = "Nova|Movement")
	void ToggleCrouch();

	UPROPERTY(BlueprintAssignable, Category = "Nova|Movement")
	FNovaGaitChanged OnGaitChanged;

	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	UNovaInteractionComponent* GetInteraction() const { return Interaction; }

	/** Ground speeds in cm/s. Crouched speed is UCharacterMovementComponent::MaxWalkSpeedCrouched. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nova|Movement", meta = (ClampMin = "0"))
	float WalkSpeed = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nova|Movement", meta = (ClampMin = "0"))
	float RunSpeed = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nova|Movement", meta = (ClampMin = "0"))
	float SprintSpeed = 650.f;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** Optional designer-authored input. If unset, a default configuration is built at runtime. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Nova|Input")
	TObjectPtr<UNovaInputConfig> InputConfig;

private:
	UNovaInputConfig* GetResolvedInputConfig();
	void RefreshGait();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleInteract();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nova|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nova|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nova|Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNovaInteractionComponent> Interaction;

	/** Runtime fallback when InputConfig is not assigned. */
	UPROPERTY(Transient)
	TObjectPtr<UNovaInputConfig> RuntimeInputConfig;

	ENovaGait Gait = ENovaGait::Run;
	bool bWantsToSprint = false;
	bool bWalkToggled = false;
};
