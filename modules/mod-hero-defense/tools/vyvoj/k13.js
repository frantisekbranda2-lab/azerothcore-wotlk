// Klient, davka 13: varovani na zemi (telegraphs.rs) na vnitrnosti benilla-wotlk - sipka nad
// jednotkou se kresli v px zaberu kamery a ctyruhelnik rozhrani nema pole blend.
const pk = require('./pk.js');

pk('crates/benilla-app/src/hero_defense/telegraphs.rs', [
[`use benilla_ui::script::BlendMode;
`, ``],
[`    camera: Query<(&Camera, &Transform), With<WorldCamera>>,
    widescreen: Option<Res<crate::video::Widescreen>>,
    anchors: Query<&BoneAttach>,`,
 `    camera: Query<(&Camera, &Transform), With<WorldCamera>>,
    anchors: Query<&BoneAttach>,`],
[`    let ui = crate::ui_script::UiScreen::of(viewport, widescreen.as_deref().is_none_or(|w| w.0));
    let px = ui.size.y / 1080.0;`,
 `    let px = viewport.y / 1080.0;`],
[`        let Some(head) =
            crate::ui_pass::project_overlay(cam, &cam_tf, anchor, viewport).map(|p| ui.point(p))
        else {
            continue;
        };`,
 `        let Some(head) = crate::ui_pass::project_overlay(cam, &cam_tf, anchor, viewport) else {
            continue;
        };`],
[`                color,
                blend: BlendMode::Blend,
                corners: Some([a, b, c, c]),`,
 `                color,
                corners: Some([a, b, c, c]),`],
[`                rect: shaft,
                z_key: overlay_z::HD_BARS,
                color,
                blend: BlendMode::Blend,
                ..default()`,
 `                rect: shaft,
                z_key: overlay_z::HD_BARS,
                color,
                ..default()`],
]);
