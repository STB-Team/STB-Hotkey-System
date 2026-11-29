#include "Settings.h"

#include <SimpleIni.hpp>

namespace HKS
{
	void Settings::Load()
	{
		constexpr auto path = L"Data/SKSE/Plugins/STB_HotkeySystem.ini";

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile(path) < 0) {
			logger::info("no INI found, using defaults (assign modifier = 0x{:X})", _assignModifier);
			return;
		}

		_assignModifier = static_cast<std::uint32_t>(
			ini.GetLongValue("Assignment", "iModifierScanCode", static_cast<long>(_assignModifier)));

		_groupModifier = static_cast<std::uint32_t>(
			ini.GetLongValue("Assignment", "iGroupModifierScanCode", static_cast<long>(_groupModifier)));
		// One key can't mean both "replace" and "stack", and a session that already gave up
		// on groups stays given up (see DisableGroups).
		if (_groupsDisabled || _groupModifier == _assignModifier) {
			_groupModifier = 0;
		}

		_padAssignModifier = static_cast<std::uint32_t>(
			ini.GetLongValue("Assignment", "iGamepadModifier", static_cast<long>(_padAssignModifier)));
		_padGroupModifier = static_cast<std::uint32_t>(
			ini.GetLongValue("Assignment", "iGamepadGroupModifier", static_cast<long>(_padGroupModifier)));
		if (_padGroupModifier == _padAssignModifier) {
			_padGroupModifier = 0;
		}

		_enableChords = ini.GetBoolValue("Assignment", "bEnableChords", _enableChords);

		_blockMenuKeys = ini.GetBoolValue("Assignment", "bBlockMenuKeys", _blockMenuKeys);

		_showAssignHint = ini.GetBoolValue("Assignment", "bShowAssignHint", _showAssignHint);

		_warnKeyConflict = ini.GetBoolValue("Assignment", "bWarnKeyConflict", _warnKeyConflict);

		_migrateVanillaHotkeys = ini.GetBoolValue("Compatibility", "bMigrateVanillaHotkeys", _migrateVanillaHotkeys);

		_debugLog = ini.GetBoolValue("Debug", "bDebugLog", _debugLog);

		_rememberHand = ini.GetBoolValue("Gameplay", "bRememberHand", _rememberHand);
		_padHotkeyMode = static_cast<int>(ini.GetLongValue("Gameplay", "iGamepadHotkeyMode", _padHotkeyMode));
		_padHotkeyModifier = static_cast<std::uint32_t>(
			ini.GetLongValue("Gameplay", "iGamepadHotkeyModifier", static_cast<long>(_padHotkeyModifier)));

		_iconAfterName = ini.GetBoolValue("Icons", "bAfterName", _iconAfterName);
		_iconScale = static_cast<float>(ini.GetDoubleValue("Icons", "fScale", _iconScale));
		_iconY = static_cast<float>(ini.GetDoubleValue("Icons", "fY", _iconY));
		_iconX = static_cast<float>(ini.GetDoubleValue("Icons", "fX", _iconX));
		_iconGap = static_cast<float>(ini.GetDoubleValue("Icons", "fGap", _iconGap));
		_iconsInv = ini.GetBoolValue("Icons", "bShow", _iconsInv);
		_showHandLabel = ini.GetBoolValue("Icons", "bShowHandLabel", _showHandLabel);
		_handLabelSize = static_cast<float>(ini.GetDoubleValue("Icons", "fHandLabelSize", _handLabelSize));
		_handLabelGap = static_cast<float>(ini.GetDoubleValue("Icons", "fHandLabelGap", _handLabelGap));

		// Per-menu overrides (default to the inventory values if unset).
		_iconsCont = ini.GetBoolValue("IconsContainer", "bShow", _iconsInv);
		_iconXCont = static_cast<float>(ini.GetDoubleValue("IconsContainer", "fX", _iconX));
		_iconGapCont = static_cast<float>(ini.GetDoubleValue("IconsContainer", "fGap", _iconGap));
		_iconsMagic = ini.GetBoolValue("IconsMagic", "bShow", _iconsInv);
		_iconXMagic = static_cast<float>(ini.GetDoubleValue("IconsMagic", "fX", _iconX));
		_iconGapMagic = static_cast<float>(ini.GetDoubleValue("IconsMagic", "fGap", _iconGap));
		_iconsFav = ini.GetBoolValue("IconsFavorites", "bShow", _iconsInv);
		_iconXFav = static_cast<float>(ini.GetDoubleValue("IconsFavorites", "fX", _iconX));
		_iconGapFav = static_cast<float>(ini.GetDoubleValue("IconsFavorites", "fGap", _iconGap));

		_iconsWidget = ini.GetBoolValue("IconsWidget", "bShow", _iconsWidget);
		_iconAnchorWidget = static_cast<int>(ini.GetLongValue("IconsWidget", "iAnchor", _iconAnchorWidget));
		_iconScaleWidget = static_cast<float>(ini.GetDoubleValue("IconsWidget", "fScale", _iconScaleWidget));
		_iconXWidget = static_cast<float>(ini.GetDoubleValue("IconsWidget", "fX", _iconXWidget));
		_iconYWidget = static_cast<float>(ini.GetDoubleValue("IconsWidget", "fY", _iconYWidget));

		logger::info("settings loaded: modifier=0x{:X} group=0x{:X} pad={}/{} padMode={} padModifier={} blockMenuKeys={} chords={} rememberHand={}",
			_assignModifier, _groupModifier, _padAssignModifier, _padGroupModifier, _padHotkeyMode, _padHotkeyModifier,
			_blockMenuKeys, _enableChords, _rememberHand);
		logger::info("icons: show inv/cont/magic/fav={}/{}/{}/{} handLabel={} afterName={} scale={} Y={} X={}/{}/{}/{} gap={}/{}/{}/{}",
			_iconsInv, _iconsCont, _iconsMagic, _iconsFav, _showHandLabel, _iconAfterName, _iconScale, _iconY,
			_iconX, _iconXCont, _iconXMagic, _iconXFav, _iconGap, _iconGapCont, _iconGapMagic, _iconGapFav);
	}
}
