// Copyright Nova City Project. All Rights Reserved.

#include "NovaCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "NovaGameplayTags.h"
#include "NovaInputConfig.h"
#include "NovaInteractionComponent.h"
#include "NovaLog.h"

ANovaCharacter::ANovaCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// The camera drives aim; the body turns toward movement.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 540.f, 0.f);
	Movement->JumpZVelocity = 500.f;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = RunSpeed;
	Movement->MaxWalkSpeedCrouched = 160.f;
	Movement->MinAnalogWalkSpeed = 20.f;
	Movement->BrakingDecelerationWalking = 2000.f;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;

	// Standard UE mannequin alignment; the Blueprint child assigns the actual mesh.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.f;
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 55.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<UNovaInteractionComponent>(TEXT("Interaction"));
}

UNovaInputConfig* ANovaCharacter::GetResolvedInputConfig()
{
	if (InputConfig)
	{
		return InputConfig;
	}
	if (!RuntimeInputConfig)
	{
		RuntimeInputConfig = UNovaInputConfig::CreateDefaultConfig(this);
	}
	return RuntimeInputConfig;
}

void ANovaCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	const APlayerController* PC = Cast<APlayerController>(Controller);
	const ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
	if (!LocalPlayer)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		const UNovaInputConfig* Config = GetResolvedInputConfig();
		if (Config && Config->MappingContext && !InputSubsystem->HasMappingContext(Config->MappingContext))
		{
			InputSubsystem->AddMappingContext(Config->MappingContext, Config->MappingPriority);
		}
	}
}

void ANovaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogNova, Error, TEXT("%s requires EnhancedInputComponent. Check DefaultInputComponentClass in DefaultInput.ini."),
		       *GetName());
		return;
	}

	const UNovaInputConfig* Config = GetResolvedInputConfig();
	if (!Config)
	{
		return;
	}

	if (Config->MoveAction)
	{
		Input->BindAction(Config->MoveAction, ETriggerEvent::Triggered, this, &ANovaCharacter::HandleMove);
	}
	if (Config->LookAction)
	{
		Input->BindAction(Config->LookAction, ETriggerEvent::Triggered, this, &ANovaCharacter::HandleLook);
	}
	if (Config->JumpAction)
	{
		Input->BindAction(Config->JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		Input->BindAction(Config->JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (Config->SprintAction)
	{
		Input->BindAction(Config->SprintAction, ETriggerEvent::Started, this, &ANovaCharacter::StartSprint);
		Input->BindAction(Config->SprintAction, ETriggerEvent::Completed, this, &ANovaCharacter::StopSprint);
	}
	if (Config->CrouchAction)
	{
		Input->BindAction(Config->CrouchAction, ETriggerEvent::Started, this, &ANovaCharacter::ToggleCrouch);
	}
	if (Config->WalkAction)
	{
		Input->BindAction(Config->WalkAction, ETriggerEvent::Started, this, &ANovaCharacter::ToggleWalk);
	}
	if (Config->InteractAction)
	{
		Input->BindAction(Config->InteractAction, ETriggerEvent::Started, this, &ANovaCharacter::HandleInteract);
	}
}

void ANovaCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void ANovaCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ANovaCharacter::HandleInteract()
{
	if (Interaction)
	{
		Interaction->TryInteract();
	}
}

void ANovaCharacter::StartSprint()
{
	bWantsToSprint = true;
	RefreshGait();
}

void ANovaCharacter::StopSprint()
{
	bWantsToSprint = false;
	RefreshGait();
}

void ANovaCharacter::ToggleWalk()
{
	bWalkToggled = !bWalkToggled;
	RefreshGait();
}

void ANovaCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ANovaCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RefreshGait();
}

void ANovaCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RefreshGait();
}

void ANovaCharacter::RefreshGait()
{
	ENovaGait NewGait = ENovaGait::Run;
	if (bWantsToSprint && !bIsCrouched)
	{
		NewGait = ENovaGait::Sprint;
	}
	else if (bWalkToggled)
	{
		NewGait = ENovaGait::Walk;
	}

	float Speed = RunSpeed;
	switch (NewGait)
	{
		case ENovaGait::Walk:
			Speed = WalkSpeed;
			break;
		case ENovaGait::Sprint:
			Speed = SprintSpeed;
			break;
		default:
			break;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;

	if (NewGait != Gait)
	{
		Gait = NewGait;
		OnGaitChanged.Broadcast(Gait);
	}
}

FGameplayTag ANovaCharacter::GetMovementStateTag() const
{
	if (bIsCrouched)
	{
		return NovaTags::State_Movement_Crouching;
	}
	switch (Gait)
	{
		case ENovaGait::Walk:
			return NovaTags::State_Movement_Walking;
		case ENovaGait::Sprint:
			return NovaTags::State_Movement_Sprinting;
		default:
			return NovaTags::State_Movement_Running;
	}
}
