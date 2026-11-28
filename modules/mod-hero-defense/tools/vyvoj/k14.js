// Klient, davka 14: prepis kouzel Hero Defense v katalogu kouzel klienta (stavebni kouzla, vizualni
// aury, kouzla hrdinu) a nazvy nasich 5 class (Melee, Ranged, Spell, DoT, Shaman).
const pk = require('./pk.js');

pk('crates/benilla-formats/src/spells/mod.rs', [
[`pub(crate) mod forms;
pub(crate) mod radius;`,
 `pub(crate) mod forms;
mod hero_defense;
mod hero_defense_heroes;
pub(crate) mod radius;`],
[`    Ok(SpellCatalog(std::sync::Arc::new(CatalogTables {
        spells,
        learned_spell,`,
 `    // Hero Defense: nazvy, ikony, mireni a hodnoty kouzel, kterymi se stavi jednotky, a kouzel
    // hrdinu (server ma stejna cisla v tabulce spell_dbc modulu mod-hero-defense).
    hero_defense::apply(&mut spells);
    Ok(SpellCatalog(std::sync::Arc::new(CatalogTables {
        spells,
        learned_spell,`],
]);

pk('crates/benilla-formats/src/chr_classes.rs', [
[`            required_expansion: u32_at(r, REQUIRED_EXPANSION_FIELD).unwrap_or(0),
        });
    }
    Ok(table)`,
 `            required_expansion: u32_at(r, REQUIRED_EXPANSION_FIELD).unwrap_or(0),
        });
    }
    // Hero Defense: nasich 5 class ma vlastni nazvy (tvorba postavy, UnitClass, tooltipy).
    for (id, name) in HD_CLASS_NAMES {
        if let Some(row) = table.by_id.get_mut(&id) {
            row.name = Some(name.to_string());
        }
        for row in table.names.iter_mut().filter(|n| n.id == id) {
            row.name = name.to_string();
            row.female = name.to_string();
            row.male = name.to_string();
        }
    }
    Ok(table)`],
]);
