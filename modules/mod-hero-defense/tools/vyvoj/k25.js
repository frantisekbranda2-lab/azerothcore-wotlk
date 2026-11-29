// Klient, davka 25: model nepritele v banneru ohlaseni vlny (PlayerModel:SetDisplayInfo).
// Addon HeroDefense kresli vlevo v banneru model nepritele podle cisla zobrazeni
// (CreatureDisplayInfo.dbc). Klient 3.3.5a takovou metodu nema, ve verzi 1.12 ji mel nas klient.
// Tady: metoda SetDisplayInfo ulozi cislo zobrazeni do stavu okna modelu a okno
// HeroDefenseNoticeModel si pujcuje "budku" stranky spolecniku (CompanionBooth), ktera uz tvora
// podle cisla zobrazeni kreslit umi; hra stranku spolecniku nema.
const pk = require('./pk.js');

pk('crates/benilla-ui/src/widget/kinds/mod.rs', [[
`    pub creature: Option<u32>,
    /// The last \`SetSequence\` id`,
`    pub creature: Option<u32>,
    /// Hero Defense: \`PlayerModel:SetDisplayInfo\`'s creature display (\`CreatureDisplayInfo.dbc\`),
    /// drawn as is; \`SetUnit\` and \`SetCreature\` drop it.
    pub display: Option<u32>,
    /// The last \`SetSequence\` id`], [
`            creature: None,
            sequence: 0,`,
`            creature: None,
            display: None,
            sequence: 0,`]]);

pk('crates/benilla-ui/src/script/modelframe.rs', [[
`                m.unit = unit;
                m.path = None;
                m.creature = None;`,
`                m.unit = unit;
                m.path = None;
                m.creature = None;
                m.display = None;`], [
`                m.unit = None;
                m.path = None;
                m.creature = u32::try_from(id).ok().filter(|&id| id != 0);`,
`                m.unit = None;
                m.path = None;
                m.creature = u32::try_from(id).ok().filter(|&id| id != 0);
                m.display = None;`], [
`    // PREVOD (Hero Defense): \`SetDisplayInfo(displayID)\`, kterou addon HeroDefense kresli model
    // nepritele v banneru ohlaseni vlny, tu zatim neni (3.3.5a ji nema; ve verzi 1.12 ji mel nas
    // klient jako \`Model::set_pane_display\`). Addon se bez ni obejde: model vynecha a text vystredi.
`,
`    // Hero Defense: \`SetDisplayInfo(displayID)\` shows a creature by its \`CreatureDisplayInfo.dbc\`
    // id (3.3.5a has no such method; later clients do, and our 1.12 client had it). The addon's
    // wave banner draws the enemy with it; 0 empties the pane. The host resolves the display at
    // render ([\`crate::widget::ModelState::display\`]).
    m.set(
        "SetDisplayInfo",
        lua.create_function(|lua, (this, id): (Table, Value)| {
            let id =
                super::binding_abi::number_arg(lua, id, "Usage: SetDisplayInfo(displayID)")?;
            with_model(lua, &this, |m| {
                m.unit = None;
                m.path = None;
                m.creature = None;
                m.display = u32::try_from(id).ok().filter(|&id| id != 0);
            })
        })?,
    )?;
`]]);

pk('crates/benilla-app/src/portrait/mod.rs', [[
`const MODEL_PANE_BOOTHS: [(&str, &str); 8] = [`,
`const MODEL_PANE_BOOTHS: [(&str, &str); 9] = [
    // Hero Defense: the wave banner's enemy model borrows the companion page's booth (the game
    // has no companion page); \`ui_companion::feed_companion_booth\` points it at the display.
    ("HeroDefenseNoticeModel", COMPANION_SLOT),`]]);

pk('crates/benilla-app/src/ui_companion.rs', [[
`    let pane = script.model_pane("CompanionModelFrame");
    let yaw = pane.as_ref().map_or(0.61, |m| m.facing);
    let display = pane.and_then(|m| m.creature).and_then(|entry| {
        let record = names.creature_record(entry);
        if record.is_none() {
            names.resolve_creature(entry, 0, &commands);
        }
        record.map(|r| r.display_id).filter(|&d| d != 0)
    });`,
`    // Hero Defense: the wave banner's enemy model (\`HeroDefenseNoticeModel\`, \`SetDisplayInfo\`)
    // borrows this booth while it is shown.
    let hd = script
        .shown_model_pane("HeroDefenseNoticeModel")
        .and_then(|_| script.model_pane("HeroDefenseNoticeModel"))
        .filter(|m| m.display.is_some());
    let pane = script.model_pane("CompanionModelFrame");
    let yaw = hd.as_ref().or(pane.as_ref()).map_or(0.61, |m| m.facing);
    let display = match hd {
        Some(m) => m.display,
        None => pane.and_then(|m| m.creature).and_then(|entry| {
            let record = names.creature_record(entry);
            if record.is_none() {
                names.resolve_creature(entry, 0, &commands);
            }
            record.map(|r| r.display_id).filter(|&d| d != 0)
        }),
    };`]]);
