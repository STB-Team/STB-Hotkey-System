#include "WidgetKeycaps.h"

#include "InventoryIcons.h"
#include "Settings.h"
#include "VTableHook.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string>

namespace HKS
{
	namespace
	{
		constexpr const char* kWidgetMenu = "equipWidget_STB";
		constexpr const char* kWidgetPath = "_root.widget";

		// The widget itself refreshes every 0.2 s; half that keeps the keycaps from trailing
		// a swap by more than a moment.
		constexpr float kTick = 0.1f;

		// Space between the row and the item's name.
		constexpr double kGap = 4.0;

		// Where a slot's text field sat before we moved it (after-the-name mode), kept on the
		// field itself: a layout preset swaps in fresh fields, which then start clean.
		constexpr const char* kSavedX = "STBhkX0";

		struct Slot
		{
			const char*  text;  // the widget's text field for this slot
			const char*  icon;  // and its item icon
			const char*  key1;  // our clips, created inside the widget clip
			const char*  key2;
			const char*  hand;
			std::int32_t depth;  // key1; key2 and the hand label take the next two
		};

		constexpr std::array kSlots{
			Slot{ "rightText", "rightIcon", "STBhkWR1", "STBhkWR2", "STBhkWRH", 0x6FFFFF00 },
			Slot{ "leftText", "leftIcon", "STBhkWL1", "STBhkWL2", "STBhkWLH", 0x6FFFFF04 },
			Slot{ "shoutText", "shoutIcon", "STBhkWS1", "STBhkWS2", "STBhkWSH", 0x6FFFFF08 },
			Slot{ "arrowText", "arrowIcon", "STBhkWA1", "STBhkWA2", "STBhkWAH", 0x6FFFFF0C },
		};

		using AdvanceHudFn = void (*)(RE::IMenu*, float, std::uint32_t);
		std::atomic<AdvanceHudFn> g_advanceHud{ nullptr };
		float                     g_elapsed = 0.0f;
		const void*               g_importedDef = nullptr;
		bool                      g_rendered = false;

		// The identity of the copy worn in this hand: its enchantment and temper come off the
		// extra list that carries the hand's worn flag. A bind names an exact instance, so an
		// enchanted sword in hand must not light up the plain sword's hotkey. And only the
		// favorited copy is the bound one (see EquipDispatch::FindInstanceList): a worn copy
		// without the star comes back empty, so its slot shows no keycap.
		ItemId WornIdentity(RE::PlayerCharacter* a_player, RE::TESForm* a_form, bool a_left)
		{
			ItemId id;
			id.form = a_form->GetFormID();
			auto* bound = a_form->As<RE::TESBoundObject>();
			auto* changes = bound ? a_player->GetInventoryChanges() : nullptr;
			if (!changes || !changes->entryList) {
				return id;
			}
			const auto wornType = a_left ? RE::ExtraDataType::kWornLeft : RE::ExtraDataType::kWorn;
			for (auto* entry : *changes->entryList) {
				if (!entry || entry->object != bound || !entry->extraLists) {
					continue;
				}
				for (auto* xl : *entry->extraLists) {
					if (!xl || !xl->HasType(wornType)) {
						continue;
					}
					if (!xl->HasType(RE::ExtraDataType::kHotkey)) {
						return {};
					}
					if (auto* e = xl->GetByType<RE::ExtraEnchantment>(); e && e->enchantment) {
						id.ench = e->enchantment->GetFormID();
					}
					if (auto* h = xl->GetByType<RE::ExtraHealth>()) {
						id.health = static_cast<std::int32_t>(std::lround(h->health * 100.0f));
					}
					return id;
				}
			}
			return id;
		}

		[[nodiscard]] bool IsTwoHanded(RE::TESForm* a_form)
		{
			auto* weap = a_form ? a_form->As<RE::TESObjectWEAP>() : nullptr;
			return weap && (weap->IsTwoHandedSword() || weap->IsTwoHandedAxe() || weap->IsBow() || weap->IsCrossbow());
		}

		// What each slot shows, by the widget's own rules: a two-hander takes the right slot
		// and leaves the left one empty; the voice slot is a shout or a power.
		std::array<ItemId, kSlots.size()> SlotItems(RE::PlayerCharacter* a_player)
		{
			std::array<ItemId, kSlots.size()> ids{};
			auto* right = a_player->GetEquippedObject(false);
			auto* left = a_player->GetEquippedObject(true);
			if (right) {
				ids[0] = WornIdentity(a_player, right, false);
			}
			if (left && !(left == right && IsTwoHanded(right))) {
				ids[1] = WornIdentity(a_player, left, true);
			}
			if (auto* voice = a_player->GetActorRuntimeData().selectedPower) {
				ids[2].form = voice->GetFormID();
			}
			if (auto* ammo = a_player->GetCurrentAmmo()) {
				ids[3] = WornIdentity(a_player, ammo, false);
			}
			return ids;
		}

		[[nodiscard]] double Num(RE::GFxValue& a_obj, const char* a_name)
		{
			RE::GFxValue v;
			return (a_obj.GetMember(a_name, &v) && v.IsNumber()) ? v.GetNumber() : 0.0;
		}

		[[nodiscard]] bool Get(RE::GFxValue& a_parent, const char* a_name, RE::GFxValue& a_out)
		{
			return a_parent.GetMember(a_name, &a_out) && a_out.IsObject();
		}

		[[nodiscard]] bool HasText(RE::GFxValue& a_text)
		{
			RE::GFxValue str;
			return a_text.GetMember("text", &str) && str.IsString() && str.GetString()[0] != '\0';
		}

		// Put a text field back where the widget had it; its _x as the widget laid it out.
		double RestoreTextX(RE::GFxValue& a_text)
		{
			RE::GFxValue saved;
			if (a_text.GetMember(kSavedX, &saved) && saved.IsNumber()) {
				a_text.SetMember("_x", saved);
				return saved.GetNumber();
			}
			return Num(a_text, "_x");
		}

		void MoveTextX(RE::GFxValue& a_text, double a_originalX, double a_x)
		{
			RE::GFxValue saved;
			if (!a_text.GetMember(kSavedX, &saved) || !saved.IsNumber()) {
				a_text.SetMember(kSavedX, RE::GFxValue{ a_originalX });
			}
			a_text.SetMember("_x", RE::GFxValue{ a_x });
		}

		// Where the slot's text starts and ends, whichever way the field is aligned, and the
		// middle of its line. Text fields keep a 2 px gutter on every side.
		struct TextBox
		{
			double start = 0.0;
			double end = 0.0;
			double mid = 0.0;
			bool   rightAligned = false;
		};

		TextBox TextBounds(RE::GFxValue& a_text)
		{
			const double x = Num(a_text, "_x");
			const double y = Num(a_text, "_y");
			const double width = Num(a_text, "_width");
			const double textWidth = Num(a_text, "textWidth");
			const double textHeight = Num(a_text, "textHeight");

			std::string  align = "left";
			RE::GFxValue format;
			if (a_text.Invoke("getTextFormat", &format) && format.IsObject()) {
				RE::GFxValue a;
				if (format.GetMember("align", &a) && a.IsString()) {
					align = a.GetString();
				}
			}

			TextBox box;
			if (align == "right") {
				box.start = x + width - 2.0 - textWidth;
				box.rightAligned = true;
			} else if (align == "center") {
				box.start = x + (width - textWidth) / 2.0;
			} else {
				box.start = x + 2.0;
			}
			box.end = box.start + textWidth;
			box.mid = y + 2.0 + textHeight / 2.0;
			return box;
		}

		// The middle and the bottom edge of the slot's item icon, in the widget's space. The
		// icon clip swaps frames per item type, so its bounds are read every time.
		[[nodiscard]] bool IconBottom(RE::GFxValue& a_widget, const char* a_icon, double& a_midX, double& a_bottomY)
		{
			RE::GFxValue icon;
			if (!Get(a_widget, a_icon, icon)) {
				return false;
			}
			RE::GFxValue visible;
			if (icon.GetMember("_visible", &visible) && visible.IsBool() && !visible.GetBool()) {
				return false;
			}
			RE::GFxValue bounds;
			if (!icon.Invoke("getBounds", &bounds, &a_widget, 1) || !bounds.IsObject()) {
				return false;
			}
			a_midX = (Num(bounds, "xMin") + Num(bounds, "xMax")) / 2.0;
			a_bottomY = Num(bounds, "yMax");
			return true;
		}

		// Move an attached clip so its middle sits on a_midY.
		void CenterOn(RE::GFxValue& a_parent, const char* a_name, double a_midY)
		{
			RE::GFxValue clip;
			if (Get(a_parent, a_name, clip)) {
				clip.SetMember("_y", RE::GFxValue{ a_midY - Num(clip, "_height") / 2.0 });
			}
		}

		void ShiftX(RE::GFxValue& a_parent, const char* a_name, double a_dx)
		{
			RE::GFxValue clip;
			if (Get(a_parent, a_name, clip)) {
				clip.SetMember("_x", RE::GFxValue{ Num(clip, "_x") + a_dx });
			}
		}

		void HideSlot(RE::GFxValue& a_widget, const Slot& a_slot)
		{
			Keycaps::Attach(&a_widget, a_slot.key1, 0, a_slot.depth, 0.0, 0.0, 100.0);
			Keycaps::Attach(&a_widget, a_slot.key2, 0, a_slot.depth + 1, 0.0, 0.0, 100.0);
			Keycaps::AttachHandLabel(&a_widget, a_slot.hand, nullptr, 0, 0.0, 0.0, a_slot.depth + 2);
		}

		void RenderSlot(RE::GFxValue& a_widget, const Slot& a_slot, const ItemId& a_id)
		{
			// The name goes back where the widget put it first, every tick: whatever we moved
			// last time is undone before anything is decided, so switching modes, binds or
			// items never leaves it stranded.
			RE::GFxValue text;
			const bool   hasField = Get(a_widget, a_slot.text, text);
			const double textX = hasField ? RestoreTextX(text) : 0.0;

			// Only a slot the widget is actually showing gets a keycap.
			std::uint32_t k1 = 0;
			std::uint32_t k2 = 0;
			std::uint32_t hands = 0;
			if (a_id && hasField && HasText(text)) {
				Keycaps::ChordKeys(a_id, k1, k2, hands);
			}
			if (k1 == 0) {
				HideSlot(a_widget, a_slot);
				return;
			}

			const int  anchor = Settings::WidgetIconAnchor();
			const bool underIcon = anchor == 1;
			auto       box = TextBounds(text);

			double iconMid = 0.0;
			double y = 0.0;
			if (underIcon) {
				if (!IconBottom(a_widget, a_slot.icon, iconMid, y)) {
					HideSlot(a_widget, a_slot);
					return;
				}
				y += Settings::WidgetIconY();
			}

			// Laid out from x = 0 -- keycap, second keycap, hand label -- measured, then moved
			// into place as one row.
			const double scale = Settings::WidgetIconScale();
			const double end1 = Keycaps::Attach(&a_widget, a_slot.key1, k1, a_slot.depth, 0.0, y, scale);
			const double end2 = Keycaps::Attach(&a_widget, a_slot.key2, k2, a_slot.depth + 1, end1 + 2.0, y, scale);
			const double keysEnd = (std::max)(end1, end2);
			Keycaps::AttachHandLabel(&a_widget, a_slot.hand, &text, hands, keysEnd + Settings::HandLabelGap(), y,
				a_slot.depth + 2);

			// Vertically: next to the name, the row sits on the middle of the text line; under
			// the icon, the keycaps hang from its bottom edge. The hand label is centred on the
			// keycap either way.
			RE::GFxValue key1;
			double       keyMid = y;
			if (Get(a_widget, a_slot.key1, key1)) {
				const double h = Num(key1, "_height");
				if (underIcon) {
					keyMid = y + h / 2.0;
				} else {
					keyMid = box.mid + Settings::WidgetIconY();
					key1.SetMember("_y", RE::GFxValue{ keyMid - h / 2.0 });
					if (k2 != 0) {
						CenterOn(a_widget, a_slot.key2, keyMid);
					}
				}
			}
			double       width = keysEnd;
			RE::GFxValue label;
			if (hands != 0 && Settings::ShowHandLabel() && Get(a_widget, a_slot.hand, label)) {
				CenterOn(a_widget, a_slot.hand, keyMid);
				width = Num(label, "_x") + Num(label, "_width");
			}

			double start = 0.0;
			switch (anchor) {
			case 1:  // centred under the icon
				start = iconMid - width / 2.0;
				break;
			case 2:  // after the name
				// A right-aligned name runs up to the edge of its box; slide it left by the
				// row's width so the row fits between the name and the box.
				if (box.rightAligned) {
					const double shift = width + kGap;
					MoveTextX(text, textX, textX - shift);
					box.end -= shift;
				}
				start = box.end + kGap;
				break;
			default:  // before the name
				start = box.start - kGap - width;
				break;
			}
			start += Settings::WidgetIconX();

			ShiftX(a_widget, a_slot.key1, start);
			if (k2 != 0) {
				ShiftX(a_widget, a_slot.key2, start);
			}
			if (hands != 0) {
				ShiftX(a_widget, a_slot.hand, start);
			}
		}

		void Update()
		{
			const bool enabled = Settings::WidgetIcons();
			if (!enabled && !g_rendered) {
				return;
			}

			auto* ui = RE::UI::GetSingleton();
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!ui || !player) {
				return;
			}
			auto menu = ui->GetMenu(kWidgetMenu);
			if (!menu || !menu->uiMovie) {
				return;
			}
			auto* movie = menu->uiMovie.get();

			// The symbol goes into the movie's definition, which outlives the menu when it is
			// hidden and shown again; import once per definition.
			if (enabled) {
				if (const void* def = movie->GetMovieDef(); def != g_importedDef) {
					Keycaps::Import(movie);
					g_importedDef = def;
					logger::info("WidgetKeycaps: keycaps injected into {}", kWidgetMenu);
				}
			}

			RE::GFxValue widget;
			if (!movie->GetVariable(&widget, kWidgetPath) || !widget.IsObject()) {
				return;
			}

			if (!enabled) {
				for (const auto& slot : kSlots) {
					RE::GFxValue text;
					if (Get(widget, slot.text, text)) {
						RestoreTextX(text);
					}
					HideSlot(widget, slot);
				}
				g_rendered = false;
				return;
			}

			const auto ids = SlotItems(player);
			for (std::size_t i = 0; i < kSlots.size(); ++i) {
				RenderSlot(widget, kSlots[i], ids[i]);
			}
			g_rendered = true;
		}

		// Кадровая UI-джоба. Другие владельцы фильма equipWidget_STB должны обращаться к
		// Scaleform в этой же фазе, а не из игровых хуков.
		void AdvanceHud(RE::IMenu* a_this, float a_interval, std::uint32_t a_time)
		{
			const auto original = g_advanceHud.load(std::memory_order_acquire);
			if (!original) {
				return;
			}
			original(a_this, a_interval, a_time);
			g_elapsed += a_interval;
			if (g_elapsed < kTick) {
				return;
			}
			g_elapsed = 0.0f;
			Update();
		}
	}

	void WidgetKeycaps::Install()
	{
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_HUDMenu[0] };
		stle::write_vfunc(vtbl.address(), 0x5, &AdvanceHud, g_advanceHud);
		logger::info("WidgetKeycaps installed (HUDMenu::AdvanceMovie)");
	}
}
