// Klient, davka 22:
//  1. Nova kouzla se sama nedavaji na akcni listu. Klient 3.3.5a postave do levelu 10 kazde nove
//     kouzlo polozi na prvni volne tlacitko; v Hero Defense tak na liste hrdiny koncila kouzla stavby
//     jednotek a kouzla hrdiny tam byla dvakrat. Listu sklada hra sama (server hd_game_hero.cpp
//     HdResetActionBar, nova kouzla addon Spellbook.lua na pokyn serveru KB), jako ve verzi 1.12.
//  2. PlayerModel:SetDisplayInfo pryc. Byla to prazdna funkce (vykresleni podle cisla modelu neni
//     prevedene); addon podle ni v banneru vlny nechaval misto pro model nepritele a text byl posunuty.
//     Bez funkce addon model vynecha a text vystredi.
const pk = require('./pk.js');

pk('crates/benilla-app/src/spell/learn_place.rs', [
[`pub(crate) fn auto_place_allowed(display: &SpellDisplay, level: u32) -> bool {
    level < AUTO_PLACE_LEVEL_LIMIT`,
 `pub(crate) fn auto_place_allowed(display: &SpellDisplay, level: u32) -> bool {
    !HD_GAME_OWNS_BAR
        && level < AUTO_PLACE_LEVEL_LIMIT`],
[`/// The classes whose spells page by form`,
 `/// Hero Defense: the game lays the hero's bar out itself (the server at game start, the addon for
/// each spell a card grants), so a learned spell is never placed here: the build spells of the
/// units stay off the bar and a hero spell is not on it twice. Off in the tests, which pin the
/// reference's registrar.
const HD_GAME_OWNS_BAR: bool = !cfg!(test);
/// The classes whose spells page by form`],
]);

pk('crates/benilla-ui/src/script/modelframe.rs', [[
`    // Hero Defense (3.3.5a tu metodu nema, pozdejsi klienti ano): \`SetDisplayInfo(displayID)\` ma
    // ukazat tvora podle \`CreatureDisplayInfo.dbc\`. Addon HeroDefense tak kresli model nepritele
    // v banneru ohlaseni vlny. PREVOD: zatim jen prijme cislo a pane vyprazdni; vykresleni podle
    // cisla modelu v tomto klientovi jeste neni (ve verzi 1.12 \`Model::set_pane_display\`).
    m.set(
        "SetDisplayInfo",
        lua.create_function(|lua, (this, id): (Table, Value)| {
            let _ = super::binding_abi::number_arg(lua, id, "Usage: SetDisplayInfo(displayID)")?;
            with_model(lua, &this, |m| {
                m.unit = None;
                m.path = None;
                m.creature = None;
            })
        })?,
    )?;

`,
`    // PREVOD (Hero Defense): \`SetDisplayInfo(displayID)\`, kterou addon HeroDefense kresli model
    // nepritele v banneru ohlaseni vlny, tu zatim neni (3.3.5a ji nema; ve verzi 1.12 ji mel nas
    // klient jako \`Model::set_pane_display\`). Addon se bez ni obejde: model vynecha a text vystredi.

`]]);
