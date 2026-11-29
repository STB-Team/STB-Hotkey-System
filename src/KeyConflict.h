#pragma once

#include <cstdint>
#include <string>

namespace HKS::KeyConflict
{
	// Readable name for a SkyUI key code (see Modifiers): "Q", "Left Ctrl", "Mouse 4", "LB".
	[[nodiscard]] std::string KeyName(std::uint32_t a_code);

	// The vanilla GAMEPLAY control this key is bound to, or "" when it is free.
	//
	// Only the gameplay context is consulted: our hotkeys never fire while a menu owns
	// input (see InputHandler::FiringSuppressed), so a menu-context binding is not a
	// functional clash.
	//
	// Hotkey1..Hotkey8 are deliberately NOT reported. Those are the vanilla favorites
	// slots on the number row, and this mod replaces that path outright (FavoritesHook
	// kills it), so binding there is the intended use rather than a conflict.
	//
	// a_id is the id the device's input events carry (a scancode, or a gamepad button mask).
	[[nodiscard]] std::string GameplayControl(RE::INPUT_DEVICE a_device, std::uint32_t a_id);
}
