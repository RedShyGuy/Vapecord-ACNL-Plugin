#include "features/cheats.hpp"
#include "core/infrastructure/Address.hpp"

namespace CTRPluginFramework {
//Fish Byte Always
	void FishAlwaysBiteRightAway(MenuEntry *entry) {
		static Address fishbite(0x1EA844);

		if(entry->WasJustActivated()) {
			fishbite.Patch(0xE3A0005A);
		}
		else if(!entry->IsActivated()) {
			fishbite.Unpatch();
		}
	}
//Fish Can't Be Scared
	void FishCantBeScared(MenuEntry *entry) {
		//a player who runs near the fish
		static Address scareByPlayer(0x1EAB18);
		//actions near the fish (swinging a tool, digging, landing another fish, ...)
		static Address scareByAction(0x1ECF04);

		if(entry->WasJustActivated()) {
			scareByPlayer.Patch(0xEA000053);
			scareByAction.Patch(0xEA000164);
		}
		else if(!entry->IsActivated()) {
			scareByPlayer.Unpatch();
			scareByAction.Unpatch();
		}
	}
}
