// Jadro, davka 4: modifikatory kouzel bez aury (vylepseni z knizek, karty, predmety a talenty hry).
// Hra vytvari modifikatory kouzel sama (HdNewSpellMod, hd_compat.cpp), bez aury, ze ktere by vznikly.
// AzerothCore u modifikatoru, ktery se uplatni na prave letici kouzlo, cetl auru bez kontroly a server
// spadl (zkouska vsech kouzel 29. 11. 2026, Ranged: Player::ApplyModToSpell). Ve vmangos modifikator
// auru nemel. Modifikator bez aury nema naboje, kouzlo si ho nemusi zaznamenat a plati vzdy.
const pj = require('./pj.js');

pj('src/server/game/Entities/Player/Player.cpp', [
[`void Player::ApplyModToSpell(SpellModifier* mod, Spell* spell)
{
    if (!spell)
        return;
`,
`void Player::ApplyModToSpell(SpellModifier* mod, Spell* spell)
{
    if (!spell)
        return;

    // Hero Defense: modifikator bez aury (vylepseni, karty a predmety hry) nema naboje ani auru,
    // kterou by si kouzlo zaznamenalo. Bez teto podminky cteni nullptr a pad serveru.
    if (!mod->ownerAura)
        return;
`],
[`bool Player::HasSpellModApplied(SpellModifier* mod, Spell* spell)
{
    if (!spell)
        return false;
`,
`bool Player::HasSpellModApplied(SpellModifier* mod, Spell* spell)
{
    if (!spell)
        return false;

    // Hero Defense: modifikator bez aury se nezaznamenava (ApplyModToSpell) a plati vzdy.
    if (!mod->ownerAura)
        return true;
`],
]);
