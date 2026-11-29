#include "GamepadGate.h"

#include "HotkeyManager.h"
#include "InputHandler.h"
#include "Modifiers.h"
#include "Settings.h"

#include <utility>
#include <vector>

namespace HKS
{
	namespace
	{
		GamepadGate::Tracker g_playerControls;

		// Would modifier + this button fire a hotkey? Resolved the way InputHandler resolves
		// the press, with the modifier counted as held, so a two-button gamepad combo that
		// includes the modifier matches here as well.
		[[nodiscard]] bool FiresHotkey(std::uint32_t a_modifier, std::uint32_t a_button)
		{
			const std::unordered_set<std::uint32_t> held{ a_modifier, a_button };
			return !HotkeyManager::GetSingleton()->ResolveChordItems(RE::INPUT_DEVICE::kGamepad, held, a_button).empty();
		}
	}

	bool GamepadGate::Withhold(Tracker& a_tracker, RE::InputEvent* a_event)
	{
		auto* button = a_event ? a_event->AsButtonEvent() : nullptr;
		if (!button || button->device.get() != RE::INPUT_DEVICE::kGamepad) {
			return false;
		}
		const auto id = button->GetIDCode();

		// Checked before anything else, the mode included: a press already hidden must take
		// its release with it even if the INI was reloaded in between.
		if (a_tracker.withheld.contains(id)) {
			if (!button->IsPressed()) {
				a_tracker.withheld.erase(id);
			}
			return true;
		}

		const auto modifier = Modifiers::GamepadHotkeyModifier();
		if (modifier != 0 && id == modifier) {
			a_tracker.modifierHeld = button->IsPressed();
			return false;  // the modifier keeps its own action (LB sprints while held)
		}

		if (Settings::GamepadHotkeyMode() != 1 || modifier == 0 || !a_tracker.modifierHeld ||
			!button->IsDown() || InputHandler::FiringSuppressed() || !FiresHotkey(modifier, id)) {
			return false;
		}
		a_tracker.withheld.insert(id);
		return true;
	}

	RE::BSEventNotifyControl GamepadGate::ProcessEvent(
		RE::PlayerControls*                  a_this,
		RE::InputEvent* const*               a_event,
		RE::BSTEventSource<RE::InputEvent*>* a_source)
	{
		const auto original = _ProcessEvent.load(std::memory_order_acquire);
		if (!original) {
			return RE::BSEventNotifyControl::kContinue;
		}

		if (!a_event || !*a_event) {
			return original(a_this, a_event, a_source);
		}

		std::vector<std::pair<RE::InputEvent*, RE::InputEvent*>> saved;
		std::vector<bool>                                        hide;
		bool                                                     any = false;
		for (auto* e = *a_event; e; e = e->next) {
			saved.emplace_back(e, e->next);
			hide.push_back(Withhold(g_playerControls, e));
			any = any || hide.back();
		}
		if (!any) {
			return original(a_this, a_event, a_source);
		}

		// Relink around what is hidden, run the original, then put every `next` back: the
		// chain belongs to the input manager and later sinks walk it again. Same as
		// MenuInputBlock does for MenuControls.
		RE::InputEvent* head = nullptr;
		RE::InputEvent* tail = nullptr;
		for (std::size_t i = 0; i < saved.size(); ++i) {
			if (hide[i]) {
				continue;
			}
			(tail ? tail->next : head) = saved[i].first;
			tail = saved[i].first;
		}
		if (tail) {
			tail->next = nullptr;
		}

		const auto result = original(a_this, &head, a_source);

		for (auto& [node, next] : saved) {
			node->next = next;
		}
		return result;
	}

	void GamepadGate::Install()
	{
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_PlayerControls[0] };  // BSTEventSink<InputEvent*>
		stle::write_vfunc(vtbl.address(), 0x1, &GamepadGate::ProcessEvent, _ProcessEvent);
		logger::info("PlayerControls::ProcessEvent hooked (gamepad hotkey mode {})", Settings::GamepadHotkeyMode());
	}
}
