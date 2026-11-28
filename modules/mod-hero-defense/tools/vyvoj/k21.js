// Klient, davka 21: prikazy addonu Hero Defense jdou serveru i bez skupiny.
// Addon posila vsechno pres SendAddonMessage("HD", text, "PARTY") a server si zpravy "HD<TAB>..."
// vezme sam (hd_core_bridge.cpp), nikomu je neposila. Klient 1.12 je posilal vzdy; klient 3.3.5a
// zpravu na kanal PARTY bez skupiny vubec neodesle. Tlacitka rozhrani (Pripojit se, Start hry,
// panel jednotky, karty, talenty...) proto mimo skupinu nedelala nic.
const pk = require('./pk.js');

pk('crates/benilla-app/src/ui_chat/input/mod.rs', [[
`    if send.distribution == D::Party && !in_party {
        debug!("chat: addon message on PARTY with no party; not sent");
        return;
    }`,
`    // Hero Defense: its own addon's commands ("HD<TAB>...") go to the server on PARTY with or
    // without a party; the server takes them itself and relays them to nobody.
    let hero_defense = send.text.starts_with(b"HD\\t");
    if send.distribution == D::Party && !in_party && !hero_defense {
        debug!("chat: addon message on PARTY with no party; not sent");
        return;
    }`]]);
