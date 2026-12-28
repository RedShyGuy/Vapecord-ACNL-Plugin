#pragma once

#include <CTRPluginFramework.hpp>

#pragma pack(push, 1)

namespace CTRPluginFramework {
    struct ItemNamePack;

    struct Item {
        //The game sets these for everything on the ground, not only for flowers (e.g. watering next to it)
        static constexpr u16 FLAG_WATERED = 0x4000;
        static constexpr u16 FLAG_BURIED = 0x8000;

        u16 ID;
        u16 Flags;

        bool operator==(const Item& item) const {
            return ID == item.ID && Flags == item.Flags;
        }

        bool operator!=(const Item& item) const {
            return ID != item.ID || Flags != item.Flags;
        }

        bool operator>(const Item&item) const {
            return (ID + Flags) > (item.ID + item.Flags);
        }

        Item operator+(const u32& val) const {
            return Item(ID + val, Flags);
        }

        operator u32() const {
            return (Flags << 16) | (ID & 0xFFFF);
        }

        Item() {
            ID = 0;
            Flags = 0;
        }

        Item(const u32 &val) {
            ID = val;
            Flags = val >> 16;
        }

        Item(u16 v_ID, u16 v_Flags) {
            ID = v_ID;
            Flags = v_Flags;
        }

        bool isBuried() const {
            return (Flags & FLAG_BURIED) != 0;
        }

    public:
        std::string GetName(void);
        bool isValid(bool IsDropped = true);
        bool isTool(void);
        static bool searchByKeyword(const std::string& keyword, ItemNamePack& foundItem);
        static bool searchAllByKeyword(const std::string& keyword, std::vector<ItemNamePack>& foundItems);

    private:
        bool isFlagValid(bool IsDropped = true);
        bool hasNoName(void);
    };

    struct ItemNamePack {
		std::string name;
		u16 ID;
	};

    extern const ItemNamePack IllegalItemNameList[296];
}

#pragma pack(pop)