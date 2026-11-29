// Klient, davka 27: kvalita predmetu 6 je cervena (zeton na novy vyber karet, changelog 120 verze 1.12).
// Puvodni klient ma na indexu 6 (Artifact) barvu e6cc80, kterou zadny predmet Hero Defense nepouziva.
// Tri mista: paleta odkazu a GetItemQualityColor, barva nazvu v popisku predmetu a test palety.
const pk = require('./pk.js');

pk('crates/benilla-ui/src/script/item_link.rs', [[
`    (0xe6, 0xcc, 0x80, "|cffe6cc80"), // 6 Artifact`,
`    // Hero Defense: red, for the card reroll token (1.12 changelog 120); the reference has
    // \`e6cc80\` here, which no Hero Defense item uses.
    (0xff, 0x20, 0x20, "|cffff2020"), // 6 Artifact`]]);

pk('crates/benilla-ui/src/script/item_stats.rs', [[
`            (6, "|cffe6cc80"),
            (7, "|cffe6cc80"),`,
`            (6, "|cffff2020"), // Hero Defense: red (item_link.rs)
            (7, "|cffe6cc80"),`]]);

pk('crates/benilla-ui/src/script/tooltip_item/names.rs', [[
`    [0.902, 0.8, 0.502],   // 6 Artifact`,
`    // Hero Defense: red (ff2020) for the card reroll token; the reference has e6cc80.
    [1.0, 0.125, 0.125],   // 6 Artifact`]]);
