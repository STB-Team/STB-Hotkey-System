#include "Modifiers.h"

#include "InputHandler.h"
#include "MenuAssign.h"
#include "Settings.h"

#include <array>

namespace HKS::Modifiers
{
	namespace
	{
		constexpr std::uint32_t kMouseBase = 256;
		constexpr std::uint32_t kGamepadBase = 266;

		// Gamepad event ids in key-code order: key code = 266 + index.
		constexpr std::array<std::uint32_t, 16> kGamepadIds{
			0x0001, 0x0002, 0x0004, 0x0008,  // D-pad up, down, left, right
			0x0010, 0x0020,                  // Start, Back
			0x0040, 0x0080,                  // left, right stick click
			0x0100, 0x0200,                  // LB, RB
			0x1000, 0x2000, 0x4000, 0x8000,  // A, B, X, Y
			0x0009, 0x000A,                  // LT, RT
		};

		constexpr std::array kDevices{ RE::INPUT_DEVICE::kKeyboard, RE::INPUT_DEVICE::kGamepad };
		constexpr std::array kKinds{ Kind::kAssign, Kind::kGroup };
	}

	std::uint32_t ToKeyCode(RE::INPUT_DEVICE a_device, std::uint32_t a_id)
	{
		switch (a_device) {
		case RE::INPUT_DEVICE::kKeyboard:
			return a_id < kMouseBase ? a_id : 0;
		case RE::INPUT_DEVICE::kMouse:
			return a_id < kGamepadBase - kMouseBase ? kMouseBase + a_id : 0;
		case RE::INPUT_DEVICE::kGamepad:
			for (std::size_t i = 0; i < kGamepadIds.size(); ++i) {
				if (kGamepadIds[i] == a_id) {
					return kGamepadBase + static_cast<std::uint32_t>(i);
				}
			}
			return 0;
		default:
			return 0;
		}
	}

	bool FromKeyCode(std::uint32_t a_code, RE::INPUT_DEVICE& a_device, std::uint32_t& a_id)
	{
		if (a_code == 0) {
			return false;
		}
		if (a_code < kMouseBase) {
			a_device = RE::INPUT_DEVICE::kKeyboard;
			a_id = a_code;
			return true;
		}
		if (a_code < kGamepadBase) {
			a_device = RE::INPUT_DEVICE::kMouse;
			a_id = a_code - kMouseBase;
			return true;
		}
		if (a_code < kGamepadBase + kGamepadIds.size()) {
			a_device = RE::INPUT_DEVICE::kGamepad;
			a_id = kGamepadIds[a_code - kGamepadBase];
			return true;
		}
		return false;
	}

	std::uint32_t Usable(Kind a_kind, RE::INPUT_DEVICE a_device)
	{
		const bool    assign = a_kind == Kind::kAssign;
		std::uint32_t code = 0;
		if (a_device == RE::INPUT_DEVICE::kKeyboard) {
			code = assign ? Settings::AssignModifier() : Settings::GroupModifier();
		} else if (a_device == RE::INPUT_DEVICE::kGamepad) {
			code = assign ? Settings::GamepadAssignModifier() : Settings::GamepadGroupModifier();
		}

		RE::INPUT_DEVICE device;
		std::uint32_t    id = 0;
		if (!FromKeyCode(code, device, id) || device != a_device || MenuAssign::MenuUsesKey(code)) {
			return 0;
		}
		return id;
	}

	bool IsModifier(RE::INPUT_DEVICE a_device, std::uint32_t a_id, Kind* a_kind)
	{
		for (const auto kind : kKinds) {
			const auto id = Usable(kind, a_device);
			if (id != 0 && id == a_id) {
				if (a_kind) {
					*a_kind = kind;
				}
				return true;
			}
		}
		return false;
	}

	bool AnyHeld()
	{
		auto* input = InputHandler::GetSingleton();
		for (const auto device : kDevices) {
			for (const auto kind : kKinds) {
				const auto id = Usable(kind, device);
				if (id != 0 && input->IsHeld(device, id)) {
					return true;
				}
			}
		}
		return false;
	}

	std::uint32_t GamepadHotkeyModifier()
	{
		RE::INPUT_DEVICE device;
		std::uint32_t    id = 0;
		return FromKeyCode(Settings::GamepadHotkeyModifier(), device, id) && device == RE::INPUT_DEVICE::kGamepad ?
		           id :
		           0;
	}

	RE::INPUT_DEVICE MenuDevice()
	{
		auto* manager = RE::BSInputDeviceManager::GetSingleton();
		return manager && manager->IsGamepadEnabled() && manager->IsGamepadConnected() ?
		           RE::INPUT_DEVICE::kGamepad :
		           RE::INPUT_DEVICE::kKeyboard;
	}
}
