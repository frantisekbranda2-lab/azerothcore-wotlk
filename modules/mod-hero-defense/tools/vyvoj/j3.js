// Jadro, davka 3: hrdina nedostava kouzla class ani schopnosti rasy z dovednosti.
// AzerothCore dava postave kouzla z levelu 1 pres dovednosti class (SkillLineAbility s ziskanim
// "pri nauceni dovednosti") a dela to znovu pri kazdem prihlaseni. Hrdina Hero Defense ma kouzla jen
// z knizek a karet (startovni z playercreateinfo_spell_custom) a rasa je jen vzhled.
const pj = require('./pj.js');

pj('src/server/game/Entities/Player/Player.cpp', [
[`void Player::learnSkillRewardedSpells(uint32 skill_id, uint32 skill_value)
{
    uint32 raceMask  = getRaceMask();`,
`// Hero Defense: dovednosti se schopnostmi ras (SkillLine.dbc, kategorie vedlejsich dovednosti).
static bool HeroDefenseIsRacialSkill(uint32 skillId)
{
    switch (skillId)
    {
        case 101:   // Dwarven Racial
        case 124:   // Tauren Racial
        case 125:   // Orc Racial
        case 126:   // Night Elf Racial
        case 220:   // Racial - Undead
        case 733:   // Racial - Troll
        case 753:   // Racial - Gnome
        case 754:   // Racial - Human
        case 756:   // Blood Elf Racial
        case 760:   // Draenei Racial
            return true;
        default:
            return false;
    }
}

void Player::learnSkillRewardedSpells(uint32 skill_id, uint32 skill_value)
{
    // Hero Defense: hrdina kouzla class ani schopnosti rasy z dovednosti nedostava. Kouzla ma jen
    // z knizek a karet hry (startovni z playercreateinfo_spell_custom), rasa je jen vzhled. Bez toho
    // jadro pri kazdem prihlaseni vraci kouzla class z levelu 1 (Heroic Strike, postoj, Auto Shot...).
    if (SkillLineEntry const* skillLine = sSkillLineStore.LookupEntry(skill_id))
        if (skillLine->categoryId == SKILL_CATEGORY_CLASS || HeroDefenseIsRacialSkill(skill_id))
            return;

    uint32 raceMask  = getRaceMask();`],
]);
