// Klient, davka 16: popis kouzla hrdiny v tooltipu - {zbran} a {dps} podle zbrane hrace a pod
// popisem kouzla (ne aury) rozpis poskozeni ze serveru (radek SD).
const pk = require('./pk.js');

pk('crates/benilla-app/src/ui_tooltip/spell_view.rs', [[
`        description: d
            .description
            .as_deref()
            .map(|t| benilla_formats::substitute(t, d, &ctx))
            .unwrap_or_default(),
        aura_description: d
            .aura_description
            .as_deref()
            .map(|t| benilla_formats::substitute(t, d, &aura_ctx))
            .unwrap_or_default(),`,
`        // Hero Defense: {zbran} a {dps} v popisu kouzla hrdiny podle zbrane hrace; pod popisem
        // kouzla (ne aury) rozpis poskozeni ze serveru.
        description: d
            .description
            .as_deref()
            .map(|t| {
                let mut text = crate::hero_defense::spell_text::expand(t, vctx.store).into_owned();
                if let Some(lines) = crate::hero_defense::spell_text::damage_lines(d.id) {
                    text.push_str(&lines);
                }
                benilla_formats::substitute(&text, d, &ctx)
            })
            .unwrap_or_default(),
        aura_description: d
            .aura_description
            .as_deref()
            .map(|t| {
                let text = crate::hero_defense::spell_text::expand(t, vctx.store);
                benilla_formats::substitute(&text, d, &aura_ctx)
            })
            .unwrap_or_default(),`]]);
