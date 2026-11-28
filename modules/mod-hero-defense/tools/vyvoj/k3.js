// Klient, davka 3: aplikace. Hero Defense plugin zaregistrovany, modely z GLB, nacitaci obrazovka,
// centralni log, hudba. Ukazatele zivotu (bars.rs) a varovani na zemi (telegraphs.rs) jsou zatim
// vypnute: stoji na vnitrnostech klienta, ktere se ve WotLK jmenuji jinak (viz docs/PREVOD.md).
const pk = require('./pk.js');

pk('crates/benilla-app/src/hero_defense.rs', [
[`mod bars;
mod cards;`,
 `// PREVOD: ukazatele zivotu jeste nejsou prevedene na benilla-wotlk (soubor bars.rs se neprekllada).
// mod bars;
mod cards;`],
[`pub(crate) mod spell_text;
mod telegraphs;`,
 `pub(crate) mod spell_text;
// PREVOD: varovani na zemi jeste nejsou prevedena na benilla-wotlk (telegraphs.rs se nepreklada).
// mod telegraphs;`],
[`    // Svet jen v oblasti hry: plan Shimmering Flats s okrajem (core/tools/region/region.json, server
    // ma data map jen tam). Terén, budovy a stromy mimo ni se nenacitaji, jine mapy vubec.
    app.insert_resource(benilla_world::terrain_stream::TerrainRegion {
        map: 1,
        min_x: -7000.0,
        max_x: -5200.0,
        min_y: -4700.0,
        max_y: -3050.0,
    });
`,
 `    // Ve verzi 1.12 se tady svet omezoval na oblast hry (TerrainRegion: zmenseny klient a server
    // meli data jen pro ni). WotLK klient i server maji cely svet, omezeni se nezapina.
`],
[`    bars::plugin(app);
    telegraphs::plugin(app);
`, ``],
[`    mut aura_times: ResMut<bars::AuraTimes>,
    mut roles: ResMut<bars::EnemyRoles>,
    mut telegraphs: ResMut<telegraphs::Telegraphs>,
`, ``],
[`    if let Some(rest) = text.strip_prefix("AD;") {
        aura_times.read(rest, time.elapsed_secs_f64());
        return;
    }
    if let Some(rest) = text.strip_prefix("ER;") {
        roles.read(rest, time.elapsed_secs_f64());
        return;
    }
`,
 `    // PREVOD: radky AD (doby debuffu) a ER (role nepratel) patri ukazatelum zivotu, TG, TGX, TM a
    // HFX varovanim na zemi; dokud nejsou prevedene, zahazuji se, do Lua nepatri.
    if ["AD;", "ER;", "TG;", "TGX;", "TM;", "HFX;"].iter().any(|p| text.starts_with(p)) {
        return;
    }
`],
[`    if telegraphs.read(&text, time.elapsed_secs_f64()) {
        return;
    }
`, ``],
[`            FogPolicy::Scene,
            false, // env_map
            None,  // stage1
            None,  // combine
            ShadeSel::Matte,
            0,    // batch_order
            None, // order
            None, // uv_anim
            None, // rgb_anim
            None, // wmo_class
            None, // sidn
            false, // window
            false, // sky_depth
            &light.0,
            None, // instance
        );`,
 `            FogPolicy::Scene,
            false, // env_map
            ShadeSel::Matte,
            0,    // batch_order
            None, // uv_anim
            None, // rgb_anim
            None, // wmo_class
            None, // sidn
            false, // window
            None, // wmo_unified
            false, // sky_depth
            &light.0,
            None, // instance
            None, // stage2
        );`],
]);

pk('crates/benilla-app/src/game_plugins.rs', [[
`            .add(crate::shaders::plugin)
            .add(BowstringPlugin)`,
`            .add(crate::shaders::plugin)
            // Hero Defense: vlastni modely (glTF), mrizka, karty, nacitaci obrazovka, data ze serveru.
            .add(crate::hero_defense::plugin)
            .add(BowstringPlugin)`]]);

pk('crates/benilla-app/src/hero_defense/remote_log.rs', [[
`        distribution: benilla_ui::script::AddonDistribution::Party,
        text: format!("HD\\tLOG;{kind};{}", clean(text)),`,
`        distribution: benilla_ui::script::AddonDistribution::Party,
        target: None,
        text: format!("HD\\tLOG;{kind};{}", clean(text)).into_bytes(),`]]);

pk('crates/benilla-app/src/loading_screen.rs', [[
`    fn snap_landed(&mut self, map: Option<u32>) {`,
`    /// Hero Defense ([\`crate::hero_defense\`] \`loading.rs\`): prubeh 0..1, kdyz obrazovka ukazuje
    /// obrazek mapy a ukazatel (ne cerny prechod), jinak None.
    pub(crate) fn hd_overlay(&self) -> Option<f32> {
        (self.active && !self.blackout).then_some(self.displayed)
    }

    fn snap_landed(&mut self, map: Option<u32>) {`]]);

pk('crates/benilla-app/src/hero_defense/loading.rs', [[
`        .add_systems(Update, update.after(crate::loading_screen::fit_loading_area));`,
`        .add_systems(Update, update);`]]);

pk('crates/benilla-app/src/sound/zone.rs', [
[`        if resolved.is_some() {
            if let Some(elwynn) = areas.0.resolve(HD_MUSIC_AREA) {`,
 `        // WotLK klient nacita cely svet, proto jen v oblasti hry: Thousand Needles (400), The
        // Shimmering Flats (439) a Mirage Raceway (2240).
        if resolved.is_some() && matches!(area, Some(400 | 439 | 2240)) {
            if let Some(elwynn) = areas.0.resolve(HD_MUSIC_AREA) {`],
[`/// \`0x460100(lo, hi)\``,
 `/// Hero Defense: \`AreaTable\` zona, jejiz hudbu klient hraje v oblasti hry (Elwynn Forest).
const HD_MUSIC_AREA: u32 = 12;

/// \`0x460100(lo, hi)\``],
]);

pk('crates/benilla-app/src/ui_pass.rs', [[
`    pub(crate) const HD_BARS: u128 = 0;`, `    pub(crate) const HD_BARS: u64 = 0;`]]);
