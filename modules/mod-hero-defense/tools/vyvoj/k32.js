// Klient, davka 32: ikona predmetu hry v batohu.
// Puvodni klient 3.3.5a bere ikonu predmetu v batohu z Item.dbc podle cisla predmetu, bez sablony ze
// serveru (0x5d7b18). Predmety Hero Defense (90200 az 91335) v Item.dbc nejsou, proto mely v batohu
// cerveny otaznik, i kdyz sablonu (a v ni displayid) klient od serveru mel: GetItemInfo i popisek
// ikonu znaly, vybava na postave taky (GetInventoryItemTexture cte sablonu). Vlastni predmety se
// u AzerothCore jinak resi upravenym Item.dbc v klientovi; tady staci ikona ze sablony.
// Verze 1.12 to nemela: klient 1.12 Item.dbc nema a ikonu bral vzdy ze sablony.
// Zkouska 29. 11. 2026: koupeny Dreveny stit (91036) z Cerneho trhu, GetContainerItemInfo vracel
// INV_Misc_QuestionMark, GetItemInfo INV_Shield_02.
const pk = require('./pk.js');

pk('crates/benilla-app/src/ui_items/feed.rs', [[
`        texture: icon,
        count,
        durability,
        quality: Some(t.quality),`,
`        // Hero Defense: an item missing from \`Item.dbc\` (the game's own, 90200-91335) takes the
        // template's display; the stock client would show the question mark.
        texture: if icons.is_some_and(|i| i.item_dbc.contains_key(&entry)) {
            icon
        } else {
            crate::ui_items::item_icon(icons, t.display_info_id)
        },
        count,
        durability,
        quality: Some(t.quality),`]]);
