// Klient, davka 28: plovouci cisla poskozeni jen od hrdiny (a skutecneho mazlicka), ne od jednotek.
// Klient ukazuje nad cilem cisla poskozeni hrace a jednotek, ktere hrac vytvoril nebo ovlada.
// Postavene jednotky Hero Defense (veze) jsou "vytvorene hracem", takze by nad kazdym nepritelem
// litala cisla od desitek jednotek; jejich poskozeni ukazuje meric poskozeni. Ve verzi 1.12 to nas
// klient resil stejne (pocital jen jednotky vyvolane hracem).
const pk = require('./pk.js');

pk('crates/benilla-app/src/combat_text/mod.rs', [[
`    let me = me?;
    if source == me {
        return Some(DamageSource::Player);
    }
    let owner = store_of(source)`,
`    let me = me?;
    if source == me {
        return Some(DamageSource::Player);
    }
    // Hero Defense: the player's built units float nothing, their damage is the meter's; only the
    // hero and a real pet or summon do.
    if store_of(source)
        .and_then(|s| s.0.object_entry())
        .is_some_and(crate::hero_defense::is_tower_unit)
    {
        return None;
    }
    let owner = store_of(source)`]]);
