#pragma once

namespace HKS
{
	// Keycaps, and the R / L hand label, next to the equipped items in STB Widgets' equipment
	// widget -- drawn from here, without touching the widget's DLL or SWF.
	//
	// The widget is a HUD-style menu ("equipWidget_STB") whose class sits at _root.widget and
	// lays its slots out as named text fields: rightText (the right hand, or a two-hander),
	// leftText, shoutText, arrowText. Every tick of the HUD we import our keycap symbol into
	// that movie once, then for each slot ask the hotkey store about the form actually worn
	// there and attach a keycap under the slot's icon, or just before its text. Attached to
	// the widget clip, the keycaps follow its position, scale, alpha, visibility and layout
	// preset for free. Without STB Widgets there is no such menu and this does nothing.
	//
	// This depends on the widget's instance names. They are ours as well, so renaming one in
	// the SWF means renaming it here.
	class WidgetKeycaps
	{
	public:
		static void Install();  // kDataLoaded
	};
}
