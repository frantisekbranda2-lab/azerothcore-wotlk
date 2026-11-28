// Klient, davka 17: strela jednotky-veze leti hned (nema animaci sesilani, na jejiz keyframe by
// strela cekala).
const pk = require('./pk.js');

pk('crates/benilla-app/src/creature_anim/spell_visual.rs', [[
`            // The release gate (inverted).
            let awaits_release = stages
                .filter(|s| s.cast != 0)
                .and_then(|s| visuals.0.kit(s.cast))
                .is_some_and(|k| k.anim_id.is_some());`,
`            // The release gate (inverted).
            // Hero Defense: vez nema animaci sesilani (model totemu je schovany nebo nema klip
            // kitu), strela by cekala na keyframe, ktery neprijde: leti hned.
            let hd_tower = units
                .get(go.caster)
                .ok()
                .and_then(|(_, store, ..)| store.0.object_entry())
                .is_some_and(crate::hero_defense::is_tower_unit);
            let awaits_release = !hd_tower
                && stages
                    .filter(|s| s.cast != 0)
                    .and_then(|s| visuals.0.kit(s.cast))
                    .is_some_and(|k| k.anim_id.is_some());`]]);
