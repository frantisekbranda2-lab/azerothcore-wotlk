// Klient, davka 20: addon HeroDefense neni "cizi addon". Klient 3.3.5a (na rozdil od 1.12) hlida,
// ze chranene funkce (seslani kouzla, vyber cile, akcni tlacitka) nevola kod addonu: nase rozhrani
// ale kouzla sesila samo (stavba jednotek z panelu, mireni kouzel, automaticky boj). Addon HeroDefense
// se proto nacita jako soucast rozhrani klienta (bez vlastnika), ostatni addony beze zmeny.
const pk = require('./pk.js');

pk('crates/benilla-app/src/ui_script/addons.rs', [[
`        // A folder addon runs tainted; the core's and the chain's secure files carry no owner.
        if matches!(self.source, Source::Dir(_)) {`,
`        // A folder addon runs tainted; the core's and the chain's secure files carry no owner.
        // Hero Defense: its own addon is part of the game's interface (it casts the build spells,
        // aims and auto-fights), so it loads as secure code, as every 1.12 addon ran.
        if matches!(self.source, Source::Dir(_)) && self.name != HD_ADDON {`],
[`/// \`req\` with the \`Interface/AddOns/\` prefix stripped, or \`None\` without it; matched`,
 `/// Hero Defense: the folder name of the game's own addon, loaded untainted ([\`Addon::load\`]).
const HD_ADDON: &str = "HeroDefense";

/// \`req\` with the \`Interface/AddOns/\` prefix stripped, or \`None\` without it; matched`],
]);
