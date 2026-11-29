#pragma once

#include "Hotkey.h"

namespace HKS
{
	// Renders hotkey keycap(s) on bound entries in the Inventory/Container/Magic/Gift/
	// Barter menus, without editing any SkyUI SWF:
	//   * PostCreate (IMenu vfunc 0x2): inject the keycap symbol (STBKeycap) at runtime
	//     and wrap InventoryListEntry.prototype.formatName so it draws the keycaps;
	//   * AdvanceMovie (IMenu vfunc 0x5): diff-stamp each entry's chord scancodes by
	//     FormID and re-render when they change (covers initial open, live re-assign and
	//     the magic menu uniformly).
	class InventoryIcons
	{
	public:
		static void Install();        // kDataLoaded
		static void LoadResources();  // kDataLoaded: prepare the keycap import request
		static void MarkDirty();      // force a re-stamp (call after an assignment)
	};

	// The keycap drawing the menus above use, for other places that draw keycaps (see
	// WidgetKeycaps). UI thread only.
	namespace Keycaps
	{
		// The chord bound to this exact item as keycap frames (SkyUI key codes, modifier
		// first), and the hand(s) the bind remembers. Zeros when nothing is bound.
		void ChordKeys(const ItemId& a_id, std::uint32_t& a_k1, std::uint32_t& a_k2, std::uint32_t& a_hands);

		// Attach (or reuse) a keycap clip named a_name under a_parent, showing a_code; a_code 0
		// hides it. Returns the keycap's right edge, 0 when nothing was drawn.
		double Attach(RE::GFxValue* a_parent, const char* a_name, std::uint32_t a_code, std::int32_t a_depth,
			double a_x, double a_y, double a_scale);

		// "R", "L" or "R L" in a text field named a_name, formatted like a_textField; a_hands 0
		// hides it.
		void AttachHandLabel(RE::GFxValue* a_parent, const char* a_name, RE::GFxValue* a_textField,
			std::uint32_t a_hands, double a_x, double a_y, std::int32_t a_depth);

		// Import the keycap symbol into a movie so Attach can use it there.
		void Import(RE::GFxMovieView* a_movie);
	}
}
