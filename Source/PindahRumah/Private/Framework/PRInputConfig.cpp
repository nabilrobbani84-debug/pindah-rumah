#include "Framework/PRInputConfig.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

void UPRInputConfig::Build()
{
    const auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
    {
        UInputAction* Action = NewObject<UInputAction>(this, Name);
        Action->ValueType = Type;
        return Action;
    };
    Context = NewObject<UInputMappingContext>(this, TEXT("IMC_PindahRumah"));
    Move = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
    Look = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
    LookStick = MakeAction(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
    Lift = MakeAction(TEXT("IA_Lift"), EInputActionValueType::Boolean);
    Lower = MakeAction(TEXT("IA_Lower"), EInputActionValueType::Boolean);
    Turn = MakeAction(TEXT("IA_Turn"), EInputActionValueType::Axis1D);
    Brace = MakeAction(TEXT("IA_Brace"), EInputActionValueType::Boolean);
    Interact = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
    Push = MakeAction(TEXT("IA_Push"), EInputActionValueType::Boolean);
    Callout = MakeAction(TEXT("IA_Callout"), EInputActionValueType::Boolean);
    Pause = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);

    // X = kanan, Y = depan. Tombol papan ketik selalu keluar di X, jadi W/S perlu ditukar sumbunya.
    const auto MapKey = [this](UInputAction* Action, const FKey& Key, bool bSwizzle = false, bool bNegate = false)
    {
        FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
        if (bSwizzle) { Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context)); }
        if (bNegate) { Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context)); }
    };
    MapKey(Move, EKeys::W, true);
    MapKey(Move, EKeys::S, true, true);
    MapKey(Move, EKeys::D);
    MapKey(Move, EKeys::A, false, true);
    MapKey(Move, EKeys::Up, true);
    MapKey(Move, EKeys::Down, true, true);
    MapKey(Move, EKeys::Right);
    MapKey(Move, EKeys::Left, false, true);
    Context->MapKey(Move, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
    MapKey(Look, EKeys::Mouse2D);
    Context->MapKey(LookStick, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
    MapKey(Lift, EKeys::SpaceBar);
    MapKey(Lift, EKeys::Gamepad_FaceButton_Bottom);
    MapKey(Lower, EKeys::LeftControl);
    MapKey(Lower, EKeys::C);
    MapKey(Lower, EKeys::Gamepad_FaceButton_Right);
    MapKey(Turn, EKeys::X);
    MapKey(Turn, EKeys::Z, false, true);
    MapKey(Turn, EKeys::Gamepad_DPad_Right);
    MapKey(Turn, EKeys::Gamepad_DPad_Left, false, true);
    MapKey(Brace, EKeys::LeftShift);
    MapKey(Brace, EKeys::Gamepad_RightTrigger);
    MapKey(Interact, EKeys::E);
    MapKey(Interact, EKeys::Gamepad_FaceButton_Left);
    MapKey(Push, EKeys::F);
    MapKey(Push, EKeys::LeftMouseButton);
    MapKey(Push, EKeys::Gamepad_RightShoulder);
    MapKey(Callout, EKeys::Q);
    MapKey(Callout, EKeys::Gamepad_FaceButton_Top);
    MapKey(Pause, EKeys::Escape);
    MapKey(Pause, EKeys::P);
    MapKey(Pause, EKeys::Gamepad_Special_Right);
}
