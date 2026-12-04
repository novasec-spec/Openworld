// Copyright Nova City Project. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NovaCharacter.h"
#include "NovaGameplayTags.h"
#include "NovaInputConfig.h"
#include "NovaInteractionComponent.h"
#include "UObject/Package.h"

BEGIN_DEFINE_SPEC(FNovaCharacterSpec, "Nova.Character",
                  EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

UWorld* World = nullptr;
ANovaCharacter* Character = nullptr;

END_DEFINE_SPEC(FNovaCharacterSpec)

void FNovaCharacterSpec::Define()
{
	Describe("Default input configuration",
	         [this]()
	         {
		         It("creates every action and a mapping context with bindings",
		            [this]()
		            {
			            const UNovaInputConfig* Config = UNovaInputConfig::CreateDefaultConfig(GetTransientPackage());
			            if (!TestNotNull(TEXT("Config"), Config))
			            {
				            return;
			            }
			            TestNotNull(TEXT("MappingContext"), Config->MappingContext.Get());
			            TestNotNull(TEXT("MoveAction"), Config->MoveAction.Get());
			            TestNotNull(TEXT("LookAction"), Config->LookAction.Get());
			            TestNotNull(TEXT("JumpAction"), Config->JumpAction.Get());
			            TestNotNull(TEXT("SprintAction"), Config->SprintAction.Get());
			            TestNotNull(TEXT("CrouchAction"), Config->CrouchAction.Get());
			            TestNotNull(TEXT("WalkAction"), Config->WalkAction.Get());
			            TestNotNull(TEXT("InteractAction"), Config->InteractAction.Get());
			            if (Config->MoveAction)
			            {
				            TestTrue(TEXT("Move is Axis2D"), Config->MoveAction->ValueType == EInputActionValueType::Axis2D);
			            }
			            if (Config->MappingContext)
			            {
				            // 5 move + 2 look + 9 button mappings
				            TestEqual(TEXT("Mapping count"), Config->MappingContext->GetMappings().Num(), 16);
			            }
		            });
	         });

	Describe("Gait",
	         [this]()
	         {
		         BeforeEach(
		             [this]()
		             {
			             World = UWorld::CreateWorld(EWorldType::Game, false);
			             FActorSpawnParameters Params;
			             Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			             Character =
			                 World ? World->SpawnActor<ANovaCharacter>(FVector::ZeroVector, FRotator::ZeroRotator, Params) : nullptr;
			             TestNotNull(TEXT("Spawned character"), Character);
		             });

		         AfterEach(
		             [this]()
		             {
			             if (World)
			             {
				             World->DestroyWorld(false);
			             }
			             World = nullptr;
			             Character = nullptr;
		             });

		         It("runs by default",
		            [this]()
		            {
			            if (!Character)
			            {
				            return;
			            }
			            TestTrue(TEXT("Gait is Run"), Character->GetGait() == ENovaGait::Run);
			            TestEqual(TEXT("Max speed"), Character->GetCharacterMovement()->MaxWalkSpeed, Character->RunSpeed);
			            TestTrue(TEXT("State tag"), Character->GetMovementStateTag() == NovaTags::State_Movement_Running);
			            TestNotNull(TEXT("Interaction component"), Character->GetInteraction());
		            });

		         It("sprints while sprint is held and returns to run on release",
		            [this]()
		            {
			            if (!Character)
			            {
				            return;
			            }
			            Character->StartSprint();
			            TestTrue(TEXT("Gait is Sprint"), Character->GetGait() == ENovaGait::Sprint);
			            TestEqual(TEXT("Sprint speed"), Character->GetCharacterMovement()->MaxWalkSpeed, Character->SprintSpeed);

			            Character->StopSprint();
			            TestTrue(TEXT("Gait is Run"), Character->GetGait() == ENovaGait::Run);
			            TestEqual(TEXT("Run speed"), Character->GetCharacterMovement()->MaxWalkSpeed, Character->RunSpeed);
		            });

		         It("toggles walking, and sprint overrides walk while held",
		            [this]()
		            {
			            if (!Character)
			            {
				            return;
			            }
			            Character->ToggleWalk();
			            TestTrue(TEXT("Gait is Walk"), Character->GetGait() == ENovaGait::Walk);
			            TestEqual(TEXT("Walk speed"), Character->GetCharacterMovement()->MaxWalkSpeed, Character->WalkSpeed);

			            Character->StartSprint();
			            TestTrue(TEXT("Sprint overrides walk"), Character->GetGait() == ENovaGait::Sprint);
			            Character->StopSprint();
			            TestTrue(TEXT("Back to Walk"), Character->GetGait() == ENovaGait::Walk);

			            Character->ToggleWalk();
			            TestTrue(TEXT("Back to Run"), Character->GetGait() == ENovaGait::Run);
		            });
	         });
}

#endif // WITH_DEV_AUTOMATION_TESTS
