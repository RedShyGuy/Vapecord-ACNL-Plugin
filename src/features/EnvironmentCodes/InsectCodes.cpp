#include <cfloat>
#include "features/cheats.hpp"
#include "core/infrastructure/Address.hpp"
#include "core/game_api/PlayerClass.hpp"
#include "core/infrastructure/PluginUtils.hpp"
#include "core/game_api/Game.hpp"
#include "core/game_api/Player.hpp"
#include "core/checks/IDChecks.hpp"
#include "core/hooks/GameLoopHook.hpp"
#include "core/HUD.hpp"

namespace CTRPluginFramework {
    u8 ConvertItemIdToInsectId(u8 itemId) {
        if (itemId >= 0x228E && itemId <= 0x22DE) {
            return itemId - 0x228E;
        }
        return 0x51; //default id
    }

    Item ConvertInsectIdToItemId(u8 insectId) {
        if (insectId <= 0x50) {
            return Item(0x228E + insectId);
        }
        return Item(0x7FFE); //invalid item
    }

     void DespawnLastInsectInstantly() {
        static Address dataPointer(0x950534);
        static Address despawnInsect(0x521754);

        u32 dataOffset = *(u32 *)dataPointer.addr;
        if (dataOffset == 0) {
            HUD::Notify(Language::getInstance()->get(TextID::INSECT_DATA_NOT_LOADED), Color::Red);
            return;
        }

        u32 lastInsectData = 0;

        u32 *piVar5;
        for (piVar5 = *(u32 **)(dataOffset + 0x1C); piVar5; piVar5 = (u32 *)piVar5[1]) {
            u32 insectData = *piVar5;
            if (!insectData) {
                continue;
            }

            if (*(u8 *)(insectData + 0xC6) != 2) {
                continue;
            }

            lastInsectData = insectData;
        }

        if (lastInsectData == 0) {
            return;
        }

        despawnInsect.Call<void>(lastInsectData);
    }

    void SetRoomPriorityForPlayer(u8 target) {
        if (Game::GetOnlinePlayerCount() <= 1) {
            return;
        }

        u8 packet[4];

        static Address updateRoomControl(0x62287C);
        static Address roomPrioritySetPacket(0x626348);
        static Address enqueuePacket(0x625488);

        u8 roomId = Game::GetRoom();

        for (u8 i = 0; i < 4; i++) {
            if (!Player::Exists(i) || !Player::IsInRoom(roomId, i)) {
                continue;
            }

            updateRoomControl.Call<void>(((*(u32 *)Address(0x954648).addr) + 0x1C0), i, i == target);
            roomPrioritySetPacket.Call<void>(packet, i, false, 0xA5, true, i == target, 4);
            enqueuePacket.Call<void>(1, 4, &packet, sizeof(packet));
        }
    }

    static u8 insectId = 0x51;

    void InsectSetIdApplySaved(MenuEntry *entry, u32 savedValue) {
        (void)entry;
        insectId = static_cast<u8>(savedValue & 0xFF);
    }

	void SpawnInsect() {
		static Address spawnInsect(0x2AC924);
		static Address dataPointer(0x950534);
		static Address functionTable(0x8694A0);

		u32 dataOffset = *(u32 *)dataPointer.addr;

		if (dataOffset == 0) {
            HUD::Notify(Language::getInstance()->get(TextID::INSECT_DATA_NOT_LOADED), Color::Red);
			return;
		}

        SetRoomPriorityForPlayer(Game::GetOnlinePlayerIndex());

        u8 insectIdLocal = insectId;

		if (insectId == 0x51) {
			insectIdLocal = Utils::Random(0, 0x50);
		}

		if (insectIdLocal > 0x50) {
			HUD::Notify(Language::getInstance()->get(TextID::INSECT_INVALID_ID), Color::Red);
			return;
		}

        /**
         * Problematic insects:
         * 0x229A (insectId 0x0C) bee breaks player loading
         * 0x229E (insectId 0x10) mantis crashes
         * 0x229F (insectId 0x11) orchid mantis crashes
         * 0x22AB (insectId 0x1D) ant crashes
         * 0x22B7 (insectId 0x29) ladybug crashes
         */
        if (insectIdLocal == 0xC || insectIdLocal == 0x10 || insectIdLocal == 0x11 || insectIdLocal == 0x1D || insectIdLocal == 0x29) {
            Item insectItem = ConvertInsectIdToItemId(insectIdLocal);
            HUD::Notify(Utils::Format(Language::getInstance()->get(TextID::INSECT_CANT_SPAWN).c_str(), insectItem.GetName().c_str()), Color::Red);
			return;
        }

		u32 *table = (u32 *)functionTable.addr;
		if (!table) {
            HUD::Notify(Language::getInstance()->get(TextID::INSECT_DATA_NOT_LOADED), Color::Red);
			return;
		}
		Address dataFunction(table[insectIdLocal]);

		float u0[3]; //probably rotation of the insect?
		float coords[3];

		if (*(u32 *)(dataOffset + 0x20) == 0) {
            DespawnLastInsectInstantly();
            return;
		}

		dataFunction.Call<bool>(coords, u0, insectIdLocal);

		float *pCoords = PlayerClass::GetInstance()->GetCoordinates();
		if (!pCoords) {
            HUD::Notify(Language::getInstance()->get(TextID::SAVE_PLAYER_NO), Color::Red);
            return;
		}

		coords[0] = pCoords[0];
		//coords[1] = pCoords[1]; //keep y coord the same to spawn at proper level
		coords[2] = pCoords[2];

		spawnInsect.Call<void>(dataOffset, insectIdLocal, coords, u0);

        //HUD::Notify(Utils::Format(Language::getInstance()->get(TextID::INSECT_SPAWNED).c_str(), *(u32 *)(*(u32 *)(dataOffset + 0x1C))));

        //u32 insectData = *(u32 *)(*(u32 *)(dataOffset + 0x1C));
        //u8 insectIdLocal = *(u8 *)(insectData + 8);
        //Item insectItem = ConvertInsectIdToItemId(insectIdLocal);
        //HUD::Notify(Utils::Format("Spawned %s (%08X)", insectItem.GetName().c_str(), insectData), Color::Green);
	}

    void DespawnAllInsects() {
        static Address dataPointer(0x950534);

		u32 dataOffset = *(u32 *)dataPointer.addr;
        if (dataOffset == 0) {
            HUD::Notify(Language::getInstance()->get(TextID::INSECT_DATA_NOT_LOADED), Color::Red);
            return;
        }

        int count = 0;

        u32 *piVar5;
        for (piVar5 = *(u32 **)(dataOffset + 0x1C); piVar5; piVar5 = (u32 *)piVar5[1]) {
            u32 insectData = *piVar5;
            if (!insectData) {
                continue;
            }

            if (*(u8 *)(insectData + 0xC6) != 2) {
                continue;
            }

            u32 vtable = *(u32 *)insectData;
            if (!vtable) {
                continue;
            }

            if (*(u8 *)(insectData + 8) == 0xC) { //0xC = bee ID
                continue;
            }

            Address(*(u32 *)(vtable + 0xA8)).Call<void>(insectData);
            count++;
        }

        HUD::Notify(Utils::Format(Language::getInstance()->get(TextID::INSECT_DESPAWNED).c_str(), count), Color::Green);
    }

	void SetInsectIdEntry(MenuEntry *entry) {
        const std::vector<std::string> options = {
            Language::getInstance()->get(TextID::INSECT_SET_ID),
            Language::getInstance()->get(TextID::INSECT_CHOOSE_LIST)
        };

        static u16 itemInsectId;

        Keyboard KB(Language::getInstance()->get(TextID::KEY_CHOOSE_OPTION), options);
        int choice = KB.Open();
        if (choice < 0) {
            return;
        }
        if (choice == 0) {
            if (PluginUtils::Input::PromptNumber<u16>({ "", true, 4, itemInsectId, TextItemChange }, itemInsectId)) {
                insectId = ConvertItemIdToInsectId(itemInsectId);
				entry->SetSavedValue(insectId);
            }
        } else {
            std::vector<std::string> insectList;
            for (u16 id = 0x228E; id <= 0x22DE; id++) {
                Item item(id);
                insectList.push_back(item.GetName().c_str());
            }

            insectList.push_back(Language::getInstance()->get(TextID::INSECT_RANDOM_INSECT));

            Keyboard listKB(Language::getInstance()->get(TextID::KEY_CHOOSE_OPTION), insectList);
            int insectChoice = listKB.Open();
            if (insectChoice < 0) {
                return;
            }
            insectId = insectChoice;
			entry->SetSavedValue(insectId);
        }
	}

    void SpawnInsectEntry(MenuEntry *entry) {
        if (Controller::IsKeysPressed(Key::R + Key::DPadUp)) {
            GameLoopHook::GetInstance()->Add([] {
                SpawnInsect();
                return true;
            });
    	}
        if (Controller::IsKeysPressed(Key::R + Key::DPadDown)) {
            GameLoopHook::GetInstance()->Add([] {
                DespawnAllInsects();
                return true;
            });
        }
    }

    /*
    insects on a tree will still flee if that tree is shaken or hit! TODO
    */
    void InsectsCantBeScared(MenuEntry *entry) {
        static Address scareWhenRunning(0x2ACC00);
        //skips every reason for fear: marked ground (net, axe, shovel, ...), players and NPCs. The fear then sinks to 0
        static Address fearChecks(0x6B18C4);

        if (entry->WasJustActivated()) {
            scareWhenRunning.Patch(0xEA00001A);
            fearChecks.Patch(0xEA000108);
        }
        else if (!entry->IsActivated()) {
            scareWhenRunning.Unpatch();
            fearChecks.Unpatch();
        }
    }
}