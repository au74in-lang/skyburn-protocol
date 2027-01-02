// Copyright Skyburn Protocol. All Rights Reserved.

#include "Input/SkyburnProtocolInputConfig.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "EnhancedActionKeyMapping.h"
#include "UObject/UObjectGlobals.h"

UInputAction* USkyburnProtocolInputConfig::LoadOrCreateAction(UObject* Outer, const TCHAR* AssetPath, const TCHAR* Name, uint8 ValueType)
{
	if (UInputAction* Loaded = Cast<UInputAction>(StaticLoadObject(UInputAction::StaticClass(), nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet)))
	{
		return Loaded;
	}

	UInputAction* Action = NewObject<UInputAction>(Outer, Name);
	Action->ValueType = static_cast<EInputActionValueType>(ValueType);
	return Action;
}

UInputMappingContext* USkyburnProtocolInputConfig::LoadOrCreateContext(UObject* Outer, const TCHAR* AssetPath, const TCHAR* Name)
{
	if (UInputMappingContext* Loaded = Cast<UInputMappingContext>(StaticLoadObject(UInputMappingContext::StaticClass(), nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet)))
	{
		return Loaded;
	}
	return NewObject<UInputMappingContext>(Outer, Name);
}

void USkyburnProtocolInputConfig::EnsureReady(UObject* Outer)
{
	if (bReady)
	{
		return;
	}

	OnFootContext = LoadOrCreateContext(Outer, TEXT("/Game/Input/IMC_OnFoot.IMC_OnFoot"), TEXT("IMC_OnFoot"));
	ShipContext = LoadOrCreateContext(Outer, TEXT("/Game/Input/IMC_Ship.IMC_Ship"), TEXT("IMC_Ship"));
	MenuContext = LoadOrCreateContext(Outer, TEXT("/Game/Input/IMC_Menu.IMC_Menu"), TEXT("IMC_Menu"));

	Move = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Move.IA_Move"), TEXT("IA_Move"), static_cast<uint8>(EInputActionValueType::Axis2D));
	Look = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Look.IA_Look"), TEXT("IA_Look"), static_cast<uint8>(EInputActionValueType::Axis2D));
	Jump = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Jump.IA_Jump"), TEXT("IA_Jump"), static_cast<uint8>(EInputActionValueType::Boolean));
	Sprint = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Sprint.IA_Sprint"), TEXT("IA_Sprint"), static_cast<uint8>(EInputActionValueType::Boolean));
	Crouch = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Crouch.IA_Crouch"), TEXT("IA_Crouch"), static_cast<uint8>(EInputActionValueType::Boolean));
	ADS = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Aim.IA_Aim"), TEXT("IA_Aim"), static_cast<uint8>(EInputActionValueType::Boolean));
	TogglePerspective = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_TogglePerspective.IA_TogglePerspective"), TEXT("IA_TogglePerspective"), static_cast<uint8>(EInputActionValueType::Boolean));
	SwapShoulder = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_SwapShoulder.IA_SwapShoulder"), TEXT("IA_SwapShoulder"), static_cast<uint8>(EInputActionValueType::Boolean));
	Interact = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Interact.IA_Interact"), TEXT("IA_Interact"), static_cast<uint8>(EInputActionValueType::Boolean));
	Inventory = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Inventory.IA_Inventory"), TEXT("IA_Inventory"), static_cast<uint8>(EInputActionValueType::Boolean));
	Map = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Map.IA_Map"), TEXT("IA_Map"), static_cast<uint8>(EInputActionValueType::Boolean));
	Fire = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Fire.IA_Fire"), TEXT("IA_Fire"), static_cast<uint8>(EInputActionValueType::Boolean));
	Reload = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Reload.IA_Reload"), TEXT("IA_Reload"), static_cast<uint8>(EInputActionValueType::Boolean));
	HotbarScroll = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_HotbarScroll.IA_HotbarScroll"), TEXT("IA_HotbarScroll"), static_cast<uint8>(EInputActionValueType::Axis1D));
	Pause = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Pause.IA_Pause"), TEXT("IA_Pause"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar1 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar1.IA_Hotbar1"), TEXT("IA_Hotbar1"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar2 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar2.IA_Hotbar2"), TEXT("IA_Hotbar2"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar3 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar3.IA_Hotbar3"), TEXT("IA_Hotbar3"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar4 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar4.IA_Hotbar4"), TEXT("IA_Hotbar4"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar5 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar5.IA_Hotbar5"), TEXT("IA_Hotbar5"), static_cast<uint8>(EInputActionValueType::Boolean));
	Hotbar6 = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Hotbar6.IA_Hotbar6"), TEXT("IA_Hotbar6"), static_cast<uint8>(EInputActionValueType::Boolean));
	ShipMove = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipMove.IA_ShipMove"), TEXT("IA_ShipMove"), static_cast<uint8>(EInputActionValueType::Axis2D));
	ShipLook = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipLook.IA_ShipLook"), TEXT("IA_ShipLook"), static_cast<uint8>(EInputActionValueType::Axis2D));
	ShipLift = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipLift.IA_ShipLift"), TEXT("IA_ShipLift"), static_cast<uint8>(EInputActionValueType::Axis1D));
	ShipBoost = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipBoost.IA_ShipBoost"), TEXT("IA_ShipBoost"), static_cast<uint8>(EInputActionValueType::Boolean));
	ShipFire = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipFire.IA_ShipFire"), TEXT("IA_ShipFire"), static_cast<uint8>(EInputActionValueType::Boolean));
	ShipExitHold = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipExitHold.IA_ShipExitHold"), TEXT("IA_ShipExitHold"), static_cast<uint8>(EInputActionValueType::Boolean));
	ShipBail = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_ShipBail.IA_ShipBail"), TEXT("IA_ShipBail"), static_cast<uint8>(EInputActionValueType::Boolean));
	AtmosphereExitHold = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_AtmosphereExitHold.IA_AtmosphereExitHold"), TEXT("IA_AtmosphereExitHold"), static_cast<uint8>(EInputActionValueType::Boolean));
	DebugOverlay = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_DebugOverlay.IA_DebugOverlay"), TEXT("IA_DebugOverlay"), static_cast<uint8>(EInputActionValueType::Boolean));
	UsePlate = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_UsePlate.IA_UsePlate"), TEXT("IA_UsePlate"), static_cast<uint8>(EInputActionValueType::Boolean));
	Ping = LoadOrCreateAction(Outer, TEXT("/Game/Input/IA_Ping.IA_Ping"), TEXT("IA_Ping"), static_cast<uint8>(EInputActionValueType::Boolean));

	auto NeedsMoveSwizzle = [](const UInputMappingContext* Context, const UInputAction* Action) -> bool
	{
		if (!Context || !Action || Context->GetMappings().Num() == 0)
		{
			return true;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
		{
			if (Mapping.Action == Action && Mapping.Key == EKeys::W)
			{
				return Mapping.Modifiers.Num() == 0;
			}
		}
		return true;
	};

	if (OnFootContext && NeedsMoveSwizzle(OnFootContext, Move))
	{
		OnFootContext->UnmapAll();
	}
	if (ShipContext && NeedsMoveSwizzle(ShipContext, ShipMove))
	{
		ShipContext->UnmapAll();
	}

	const bool bNeedsRuntimeMaps = !OnFootContext || OnFootContext->GetMappings().Num() == 0 || !ShipContext || ShipContext->GetMappings().Num() == 0;
	if (bNeedsRuntimeMaps)
	{
		BuildDefaultMappings();
	}

	if (OnFootContext)
	{
		if (UInputAction* OldADS = Cast<UInputAction>(StaticLoadObject(UInputAction::StaticClass(), nullptr, TEXT("/Game/Input/IA_ADS.IA_ADS"), nullptr, LOAD_NoWarn | LOAD_Quiet)))
		{
			OnFootContext->UnmapAllKeysFromAction(OldADS);
		}
		if (ADS)
		{
			bool bHasAim = false;
			for (const FEnhancedActionKeyMapping& Mapping : OnFootContext->GetMappings())
			{
				if (Mapping.Action == ADS && Mapping.Key == EKeys::RightMouseButton)
				{
					bHasAim = true;
				}
			}
			if (!bHasAim) OnFootContext->MapKey(ADS, EKeys::RightMouseButton);
		}
		if (SwapShoulder)
		{
			OnFootContext->UnmapKey(SwapShoulder, EKeys::LeftAlt);
			OnFootContext->UnmapKey(SwapShoulder, EKeys::RightAlt);
			OnFootContext->UnmapKey(SwapShoulder, EKeys::MiddleMouseButton);
		}
	}

	auto HasKey = [](const UInputMappingContext* Context, const UInputAction* Action, const FKey& Key) -> bool
	{
		if (!Context || !Action)
		{
			return false;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
		{
			if (Mapping.Action == Action && Mapping.Key == Key)
			{
				return true;
			}
		}
		return false;
	};
	if (OnFootContext && Map && !HasKey(OnFootContext, Map, EKeys::M))
	{
		OnFootContext->MapKey(Map, EKeys::M);
	}
	if (OnFootContext && UsePlate && !HasKey(OnFootContext, UsePlate, EKeys::H))
	{
		OnFootContext->MapKey(UsePlate, EKeys::H);
	}
	if (OnFootContext && Ping && !HasKey(OnFootContext, Ping, EKeys::MiddleMouseButton))
	{
		OnFootContext->MapKey(Ping, EKeys::MiddleMouseButton);
	}
	if (OnFootContext && Inventory && !HasKey(OnFootContext, Inventory, EKeys::I))
	{
		OnFootContext->MapKey(Inventory, EKeys::I);
	}

	if (OnFootContext && SwapShoulder && !HasKey(OnFootContext, SwapShoulder, EKeys::X))
	{
		OnFootContext->MapKey(SwapShoulder, EKeys::X);
	}

	bReady = true;
}

void USkyburnProtocolInputConfig::BuildDefaultMappings()
{
	auto BindKey = [](UInputMappingContext* Context, UInputAction* Action, const FKey& Key)
	{
		if (Context && Action)
		{
			Context->MapKey(Action, Key);
		}
	};

	if (OnFootContext && OnFootContext->GetMappings().Num() == 0)
	{
		{
			FEnhancedActionKeyMapping& MoveW = OnFootContext->MapKey(Move, EKeys::W);
			UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(OnFootContext);
			SwizzleW->Order = EInputAxisSwizzle::YXZ;
			MoveW.Modifiers.Add(SwizzleW);

			FEnhancedActionKeyMapping& MoveS = OnFootContext->MapKey(Move, EKeys::S);
			UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(OnFootContext);
			SwizzleS->Order = EInputAxisSwizzle::YXZ;
			UInputModifierNegate* NegateS = NewObject<UInputModifierNegate>(OnFootContext);
			MoveS.Modifiers.Add(SwizzleS);
			MoveS.Modifiers.Add(NegateS);

			FEnhancedActionKeyMapping& MoveA = OnFootContext->MapKey(Move, EKeys::A);
			UInputModifierNegate* NegateA = NewObject<UInputModifierNegate>(OnFootContext);
			MoveA.Modifiers.Add(NegateA);
			OnFootContext->MapKey(Move, EKeys::D);
		}

		BindKey(OnFootContext, Look, EKeys::Mouse2D);
		{
			FEnhancedActionKeyMapping& LookUp = OnFootContext->MapKey(Look, EKeys::Up);
			UInputModifierSwizzleAxis* SwizzleUp = NewObject<UInputModifierSwizzleAxis>(OnFootContext);
			SwizzleUp->Order = EInputAxisSwizzle::YXZ;
			LookUp.Modifiers.Add(SwizzleUp);

			FEnhancedActionKeyMapping& LookDown = OnFootContext->MapKey(Look, EKeys::Down);
			UInputModifierSwizzleAxis* SwizzleDown = NewObject<UInputModifierSwizzleAxis>(OnFootContext);
			SwizzleDown->Order = EInputAxisSwizzle::YXZ;
			UInputModifierNegate* NegateDown = NewObject<UInputModifierNegate>(OnFootContext);
			LookDown.Modifiers.Add(SwizzleDown);
			LookDown.Modifiers.Add(NegateDown);

			FEnhancedActionKeyMapping& LookLeft = OnFootContext->MapKey(Look, EKeys::Left);
			UInputModifierNegate* NegateLeft = NewObject<UInputModifierNegate>(OnFootContext);
			LookLeft.Modifiers.Add(NegateLeft);
			OnFootContext->MapKey(Look, EKeys::Right);
		}
		BindKey(OnFootContext, Jump, EKeys::SpaceBar);
		BindKey(OnFootContext, Sprint, EKeys::LeftShift);
		BindKey(OnFootContext, Crouch, EKeys::C);
		BindKey(OnFootContext, Crouch, EKeys::LeftControl);
		BindKey(OnFootContext, ADS, EKeys::RightMouseButton);
		BindKey(OnFootContext, TogglePerspective, EKeys::V);
		BindKey(OnFootContext, SwapShoulder, EKeys::X);
		BindKey(OnFootContext, Interact, EKeys::E);
		BindKey(OnFootContext, Inventory, EKeys::Tab);
		BindKey(OnFootContext, Inventory, EKeys::I);
		BindKey(OnFootContext, Map, EKeys::M);
		BindKey(OnFootContext, Fire, EKeys::LeftMouseButton);
		BindKey(OnFootContext, Reload, EKeys::R);
		BindKey(OnFootContext, HotbarScroll, EKeys::MouseWheelAxis);
		BindKey(OnFootContext, Pause, EKeys::Escape);
		BindKey(OnFootContext, Hotbar1, EKeys::One);
		BindKey(OnFootContext, Hotbar2, EKeys::Two);
		BindKey(OnFootContext, Hotbar3, EKeys::Three);
		BindKey(OnFootContext, Hotbar4, EKeys::Four);
		BindKey(OnFootContext, Hotbar5, EKeys::Five);
		BindKey(OnFootContext, Hotbar6, EKeys::Six);
		BindKey(OnFootContext, DebugOverlay, EKeys::F3);
		BindKey(OnFootContext, UsePlate, EKeys::H);
		BindKey(OnFootContext, Ping, EKeys::MiddleMouseButton);
	}

	if (ShipContext && ShipContext->GetMappings().Num() == 0)
	{
		{
			FEnhancedActionKeyMapping& ShipW = ShipContext->MapKey(ShipMove, EKeys::W);
			UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(ShipContext);
			SwizzleW->Order = EInputAxisSwizzle::YXZ;
			ShipW.Modifiers.Add(SwizzleW);

			FEnhancedActionKeyMapping& ShipS = ShipContext->MapKey(ShipMove, EKeys::S);
			UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(ShipContext);
			SwizzleS->Order = EInputAxisSwizzle::YXZ;
			UInputModifierNegate* NegateS = NewObject<UInputModifierNegate>(ShipContext);
			ShipS.Modifiers.Add(SwizzleS);
			ShipS.Modifiers.Add(NegateS);

			FEnhancedActionKeyMapping& ShipA = ShipContext->MapKey(ShipMove, EKeys::A);
			UInputModifierNegate* NegateA = NewObject<UInputModifierNegate>(ShipContext);
			ShipA.Modifiers.Add(NegateA);
			ShipContext->MapKey(ShipMove, EKeys::D);
		}
		BindKey(ShipContext, ShipLook, EKeys::Mouse2D);
		BindKey(ShipContext, ShipLift, EKeys::SpaceBar);
		BindKey(ShipContext, ShipBoost, EKeys::LeftShift);
		BindKey(ShipContext, ShipFire, EKeys::LeftMouseButton);
		BindKey(ShipContext, ShipExitHold, EKeys::E);
		BindKey(ShipContext, ShipBail, EKeys::F);
		BindKey(ShipContext, AtmosphereExitHold, EKeys::E);
		BindKey(ShipContext, TogglePerspective, EKeys::V);
		BindKey(ShipContext, Map, EKeys::M);
		BindKey(ShipContext, Pause, EKeys::Escape);
		BindKey(ShipContext, DebugOverlay, EKeys::F3);
	}

	if (MenuContext && MenuContext->GetMappings().Num() == 0)
	{
		BindKey(MenuContext, Inventory, EKeys::Tab);
		BindKey(MenuContext, Inventory, EKeys::I);
		BindKey(MenuContext, Map, EKeys::M);
		BindKey(MenuContext, Pause, EKeys::Escape);
		BindKey(MenuContext, DebugOverlay, EKeys::F3);
	}
}
