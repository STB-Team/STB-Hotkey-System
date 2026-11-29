#pragma once

#include <cstdint>

namespace HKS::Modifiers
{
	// Key codes as SKSE and SkyUI number them: keyboard scancodes as they are, mouse
	// buttons from 256, gamepad buttons from 266 (D-pad up, down, left, right, Start, Back,
	// left and right stick click, LB, RB, A, B, X, Y, LT, RT). Input events carry something
	// else for the gamepad -- XInput button masks, and 9/10 for the triggers -- so every
	// gamepad setting, menu control and keycap goes through these. 0 = no such key.
	[[nodiscard]] std::uint32_t ToKeyCode(RE::INPUT_DEVICE a_device, std::uint32_t a_id);
	[[nodiscard]] bool          FromKeyCode(std::uint32_t a_code, RE::INPUT_DEVICE& a_device, std::uint32_t& a_id);

	enum class Kind
	{
		kAssign,  // replaces what the key holds
		kGroup,   // stacks onto it
	};

	// The modifier of this kind on this device, as the id its input events carry. 0 when
	// the device has none, or when the open menu uses that key for one of its own controls
	// (MenuAssign::MenuUsesKey) -- there it belongs to the menu.
	[[nodiscard]] std::uint32_t Usable(Kind a_kind, RE::INPUT_DEVICE a_device);

	// Is this key a usable modifier? a_kind receives which one.
	[[nodiscard]] bool IsModifier(RE::INPUT_DEVICE a_device, std::uint32_t a_id, Kind* a_kind = nullptr);

	// Any usable modifier, on any device, held right now.
	[[nodiscard]] bool AnyHeld();

	// The gamepad button iGamepadHotkeyMode 1 needs held for a hotkey to fire, as the id its
	// input events carry. 0 when the setting is not a gamepad button.
	[[nodiscard]] std::uint32_t GamepadHotkeyModifier();

	// The device whose button art the menus are drawing: the gamepad while it is enabled
	// and connected, the keyboard otherwise.
	[[nodiscard]] RE::INPUT_DEVICE MenuDevice();
}
