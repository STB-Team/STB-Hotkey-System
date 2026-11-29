#pragma once

#include <atomic>
#include <cstdint>
#include <unordered_set>

namespace HKS
{
	// iGamepadHotkeyMode 1: a gamepad hotkey fires only while iGamepadHotkeyModifier is
	// held, and then the button's own game action is withheld -- LB + X equips the bound
	// item without also readying the weapon. Without the modifier the button does what it
	// always does. (Mode 0, the default, fires on the button alone like a keyboard key and
	// withholds nothing.)
	//
	// The game hears gamepad buttons through two input sinks: PlayerControls (A, X, Y, the
	// triggers, shoulders and sticks) and MenuControls (B, Start, Back, the D-pad). Each gets
	// its own Tracker and walks its own copy of the same event chain, so the two reach the
	// same decisions without sharing state. The hotkey itself is fired by InputHandler, which
	// always sees the whole chain and applies the same rule.
	class GamepadGate
	{
	public:
		struct Tracker
		{
			bool                              modifierHeld = false;
			std::unordered_set<std::uint32_t> withheld;  // buttons whose press was hidden
		};

		static void Install();

		// Step a_tracker over one event and say whether this sink should not see it. Call it
		// for every event of a chain, in order. A hidden press keeps its repeats and its
		// release hidden too, so the sink never sees one half of a pair.
		[[nodiscard]] static bool Withhold(Tracker& a_tracker, RE::InputEvent* a_event);

	private:
		static RE::BSEventNotifyControl ProcessEvent(
			RE::PlayerControls*                  a_this,
			RE::InputEvent* const*               a_event,
			RE::BSTEventSource<RE::InputEvent*>* a_source);

		static inline std::atomic<decltype(&GamepadGate::ProcessEvent)> _ProcessEvent{ nullptr };
	};
}
