// Klient, davka 4: dokonceni davky 3 (hudba, klic vrstvy ukazatelu, pozadavky na kameru divaka).
const pk = require('./pk.js');

pk('crates/benilla-app/src/hero_defense.rs', [[
`// Klik na ukazatel zivotu = vyber jednotky (target::hover).
pub(crate) use bars::BarHits;
`,
`// Klik na ukazatel zivotu = vyber jednotky (target::hover).
// PREVOD: pub(crate) use bars::BarHits;
`]]);

pk('crates/benilla-app/src/sound/zone.rs', [
[`        if resolved.is_some() {
            if let Some(elwynn) = areas.0.resolve(HD_MUSIC_AREA) {`,
 `        // WotLK klient nacita cely svet, proto jen v oblasti hry: Thousand Needles (400), The
        // Shimmering Flats (439) a Mirage Raceway (2240).
        if resolved.is_some() && matches!(area, Some(400 | 439 | 2240)) {
            if let Some(elwynn) = areas.0.resolve(HD_MUSIC_AREA) {`],
[`fn music_delay_ms(`,
 `/// Hero Defense: \`AreaTable\` zona, jejiz hudbu klient hraje v oblasti hry (Elwynn Forest).
const HD_MUSIC_AREA: u32 = 12;

fn music_delay_ms(`],
]);

pk('crates/benilla-app/src/ui_pass.rs', [[
`    pub(crate) const HD_BARS: u128 = 0;`, `    pub(crate) const HD_BARS: u64 = 0;`]]);

pk('crates/benilla-app/src/player/camera_view.rs', [[
`            CameraViewRequest::FlipYaw(degrees) => {`,
`            // PREVOD: kamera divaka a pohled Hero Defense (HeroDefense_Spectate,
            // HeroDefense_CameraPose) jeste nejsou na benilla-wotlk prevedene; pozadavek se zahodi.
            CameraViewRequest::HdSpectate(_) | CameraViewRequest::HdPose { .. } => {}
            CameraViewRequest::FlipYaw(degrees) => {`]]);
