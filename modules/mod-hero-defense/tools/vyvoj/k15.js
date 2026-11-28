// Klient, davka 15: strop zkraceni cooldownu schopnosti hrdiny (80 % ze vsech zdroju dohromady),
// jako server.
const pk = require('./pk.js');

pk('crates/benilla-app/src/spell/mods.rs', [[
`        if flat == 0 && pct == 0 {
            return None;
        }
        // The \`+100\` and the clamp at 0, once, here.`,
`        if flat == 0 && pct == 0 {
            return None;
        }
        // Hero Defense: schopnost hrdiny (vlastni bit rodiny 32 az 63) ma strop zkraceni cooldownu.
        if op == OP_COOLDOWN && (d.spell_family_flags >> 32) as u32 != 0 {
            pct = pct.max(-HD_MAX_TOTAL_CD_REDUCTION_PCT);
        }
        // The \`+100\` and the clamp at 0, once, here.`]]);
