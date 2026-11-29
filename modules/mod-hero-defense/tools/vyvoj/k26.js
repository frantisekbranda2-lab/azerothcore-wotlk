// Klient, davka 26: nazvy a barvy modifikatoru predmetu v popisku (tooltipu) predmetu.
// Server dava kazdemu kusu vybavy modifikatory jako cisla enchantu, ktera v SpellItemEnchantment.dbc
// nejsou: uroven kusu 39000 + uroven (slot 2) a modifikatory 40000 + typ * 1000 + hodnota (sloty
// 3, 4, 5, 6 a 0; server hd_items.cpp). Klient 3.3.5a ma v techto slotech drahokamy, bonus za
// drahokamy a prismaticky enchant a radek bez jmena vynecha, takze popisek neukazal nic.
//  - tabulka nazvu enchantu dostane nazvy modifikatoru (hero_defense/item_names.rs, z verze 1.12),
//  - pruchod sloty v popisku vypise modifikator jako obycejny radek: uroven modre, modifikatory zelene.
const pk = require('./pk.js');

pk('crates/benilla-app/src/entities.rs', [[
`    match benilla_formats::load_enchant_catalog(&mut chain) {
        Ok(enchants) => {
            let gems = benilla_formats::load_gem_properties(&mut chain).unwrap_or_else(|e| {`,
`    match benilla_formats::load_enchant_catalog(&mut chain) {
        Ok(mut enchants) => {
            // Hero Defense: item modifiers rolled per instance (\`hero_defense/item_names.rs\`).
            enchants.add_names(crate::hero_defense::item_names::hd_enchant_names());
            let gems = benilla_formats::load_gem_properties(&mut chain).unwrap_or_else(|e| {`]]);

pk('crates/benilla-ui/src/script/tooltip_item/sockets.rs', [[
`        let socket = slot.checked_sub(2).filter(|&s| s <= 2).map(usize::from);
        let current = enchants.iter().find(|e| e.slot == slot);
`,
`        let socket = slot.checked_sub(2).filter(|&s| s <= 2).map(usize::from);
        let current = enchants.iter().find(|e| e.slot == slot);
        // Hero Defense: an item modifier the server rolls onto each instance (enchant ids no
        // \`SpellItemEnchantment\` row carries: the tier line 39000s, the affixes 40000 and up,
        // server \`hd_items.cpp\`) is a plain line whichever slot it sits in, the tier blue and
        // the affixes green; never a gem, a socket bonus or the prismatic enchant.
        if let Some(e) = current.filter(|e| e.id >= HD_TIER_ENCHANT_FIRST) {
            if !e.name.is_empty() {
                let color = if e.id >= HD_AFFIX_ENCHANT_FIRST {
                    GREEN
                } else {
                    HD_TIER_BLUE
                };
                append_line(lua, this, (e.name.clone(), color), None, false)?;
            }
            continue;
        }
`]]);
