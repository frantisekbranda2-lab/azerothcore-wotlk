// Jadro, davka 2: sloty vybavy hrdiny jako ve verzi 1.12 (Player::FindEquipSlot).
// Hrdina nosi jen helmu, hrudnik, nohy, boty, jeden prsten, jeden trinket a jednu zbran; ostatni
// sloty ve hre nejsou (okno postavy addonu je ani neukazuje). Popis: docs/PREVOD.md.
const pj = require('./pj.js');

pj('src/server/game/Entities/Player/PlayerStorage.cpp', [
[`        default:
            return NULL_SLOT;
    }

    if (slot != NULL_SLOT)
    {
        if (swap || !GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            for (uint8 i = 0; i < 4; ++i)
                if (slots[i] == slot)
                    return slot;
    }`,
`        default:
            return NULL_SLOT;
    }

    // Hero Defense: hrdina nosi jen helmu, hrudnik, nohy, boty, jeden prsten, jeden trinket a jednu
    // zbran (Ranged luk, pusku nebo kusi, ostatni zbran v prave ruce), Melee (Warrior) navic stit
    // v leve ruce a Shaman druhou sekeru do jedne ruky v leve. Ostatni sloty ve hre nejsou (okno
    // postavy v addonu, Character.lua). Tasky zustavaji.
    for (uint8& s : slots)
    {
        switch (s)
        {
            case EQUIPMENT_SLOT_HEAD:
            case EQUIPMENT_SLOT_CHEST:
            case EQUIPMENT_SLOT_LEGS:
            case EQUIPMENT_SLOT_FEET:
            case EQUIPMENT_SLOT_FINGER1:
            case EQUIPMENT_SLOT_TRINKET1:
            case NULL_SLOT:
                break;
            case EQUIPMENT_SLOT_OFFHAND:
                // Jen stit Melee a druha sekera Shamana (zadna jina zbran ani predmet do leve ruky).
                if (!(getClass() == CLASS_WARRIOR && proto->InventoryType == INVTYPE_SHIELD)
                    && !(getClass() == CLASS_SHAMAN && proto->Class == ITEM_CLASS_WEAPON && proto->SubClass == ITEM_SUBCLASS_WEAPON_AXE
                        && (proto->InventoryType == INVTYPE_WEAPON || proto->InventoryType == INVTYPE_WEAPONOFFHAND)))
                    s = NULL_SLOT;
                break;
            case EQUIPMENT_SLOT_MAINHAND:
                if (getClass() == CLASS_HUNTER)
                    s = NULL_SLOT;
                break;
            case EQUIPMENT_SLOT_RANGED:
                if (getClass() != CLASS_HUNTER)
                    s = NULL_SLOT;
                break;
            default:
                if (s < INVENTORY_SLOT_BAG_START || s >= INVENTORY_SLOT_BAG_END)
                    s = NULL_SLOT;
                break;
        }
    }

    if (slot != NULL_SLOT)
    {
        if (swap || !GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            for (uint8 i = 0; i < 4; ++i)
                if (slots[i] == slot)
                    return slot;
    }`],
]);
