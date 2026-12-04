// Copyright Nova City Project. All Rights Reserved.

#include "NovaInputConfig.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace NovaInput
{
static UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType)
{
	UInputAction* Action = NewObject<UInputAction>(Outer, FName(Name), RF_Transient);
	Action->ValueType = ValueType;
	return Action;
}

static UInputModifierNegate* MakeNegate(UObject* Outer, bool bX, bool bY)
{
	UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Outer, NAME_None, RF_Transient);
	Negate->bX = bX;
	Negate->bY = bY;
	Negate->bZ = false;
	return Negate;
}

static UInputModifierSwizzleAxis* MakeSwizzleYXZ(UObject* Outer)
{
	UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Outer, NAME_None, RF_Transient);
	Swizzle->Order = EInputAxisSwizzle::YXZ;
	return Swizzle;
}

static UInputModifierDeadZone* MakeDeadZone(UObject* Outer)
{
	UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(Outer, NAME_None, RF_Transient);
	DeadZone->LowerThreshold = 0.2f;
	DeadZone->UpperThreshold = 1.f;
	return DeadZone;
}
} // namespace NovaInput

UNovaInputConfig* UNovaInputConfig::CreateDefaultConfig(UObject* Outer)
{
	using namespace NovaInput;

	UNovaInputConfig* Config = NewObject<UNovaInputConfig>(Outer, TEXT("NovaDefaultInputConfig"), RF_Transient);
	UInputMappingContext* Context = NewObject<UInputMappingContext>(Config, TEXT("IMC_NovaDefault"), RF_Transient);
	Config->MappingContext = Context;

	Config->MoveAction = MakeAction(Config, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	Config->LookAction = MakeAction(Config, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Config->JumpAction = MakeAction(Config, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	Config->SprintAction = MakeAction(Config, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	Config->CrouchAction = MakeAction(Config, TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	Config->WalkAction = MakeAction(Config, TEXT("IA_Walk"), EInputActionValueType::Boolean);
	Config->InteractAction = MakeAction(Config, TEXT("IA_Interact"), EInputActionValueType::Boolean);

	// Move: WASD produce a 2D vector (X = right, Y = forward) via swizzle/negate, as in Epic's templates.
	Context->MapKey(Config->MoveAction, EKeys::D);
	Context->MapKey(Config->MoveAction, EKeys::A).Modifiers.Add(MakeNegate(Context, true, false));
	Context->MapKey(Config->MoveAction, EKeys::W).Modifiers.Add(MakeSwizzleYXZ(Context));
	{
		FEnhancedActionKeyMapping& Back = Context->MapKey(Config->MoveAction, EKeys::S);
		Back.Modifiers.Add(MakeSwizzleYXZ(Context));
		Back.Modifiers.Add(MakeNegate(Context, true, false));
	}
	Context->MapKey(Config->MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(MakeDeadZone(Context));

	// Look
	Context->MapKey(Config->LookAction, EKeys::Mouse2D).Modifiers.Add(MakeNegate(Context, false, true));
	{
		FEnhancedActionKeyMapping& Stick = Context->MapKey(Config->LookAction, EKeys::Gamepad_Right2D);
		Stick.Modifiers.Add(MakeDeadZone(Context));
		Stick.Modifiers.Add(MakeNegate(Context, false, true));
	}

	// Buttons
	Context->MapKey(Config->JumpAction, EKeys::SpaceBar);
	Context->MapKey(Config->JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(Config->SprintAction, EKeys::LeftShift);
	Context->MapKey(Config->SprintAction, EKeys::Gamepad_LeftThumbstick);
	Context->MapKey(Config->CrouchAction, EKeys::C);
	Context->MapKey(Config->CrouchAction, EKeys::Gamepad_FaceButton_Right);
	Context->MapKey(Config->WalkAction, EKeys::LeftAlt);
	Context->MapKey(Config->InteractAction, EKeys::E);
	Context->MapKey(Config->InteractAction, EKeys::Gamepad_FaceButton_Left);

	return Config;
}
