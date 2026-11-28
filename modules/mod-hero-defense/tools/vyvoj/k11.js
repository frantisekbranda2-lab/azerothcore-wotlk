// Klient, davka 11: ukazatele zivotu nad jednotkami (hero_defense/bars.rs) na vnitrnosti
// benilla-wotlk: vztah k hraci pres target::ring, aury z UnitAuras (3.3.5a posila dobu aury primo),
// ctyruhelniky rozhrani bez barev rohu (prechod v pruzich), souradnice = px zaberu kamery.
const pk = require('./pk.js');
const F = 'crates/benilla-app/src/hero_defense/bars.rs';

pk(F, [
// ---- importy -------------------------------------------------------------------------------
[`use benilla_protocol::EntityKind;
use benilla_ui::script::{BlendMode, JustifyH, JustifyV, Outline};
use benilla_world::view::WorldCamera;

use crate::entities::{overhead_anchor, BoneAttach, OverheadFallback};
use crate::net::{Embodied, Guid, NetEntity, ObjectStore};
use crate::target::{Hovered, RelationWorld, Selection};
use crate::ui_pass::{overlay_z, UiQuad, UiQuadAppend, UiQuads};
use crate::ui_text::{layout_text_quads, FontSpec, Justify, TextSeat};`,
 `use benilla_protocol::EntityKind;
use benilla_ui::script::{JustifyH, JustifyV, Outline, TextWrap};
use benilla_world::view::WorldCamera;

use crate::entities::{overhead_anchor, BoneAttach, OverheadFallback};
use crate::net::{Guid, NetEntity, ObjectStore, Reputations, SelfPlayer};
use crate::target::ring::can_attack_from_player;
use crate::target::{ring_reaction, Factions, Hovered, Selection};
use crate::ui_pass::{overlay_z, UiQuad, UiQuadAppend, UiQuads};
use crate::ui_text::{layout_text_quads, FontSpec, Justify, TextSeat};
use crate::unit_auras::UnitAuras;`],
[`/// Sloty aur 1.12: buffy 0 az 31, debuffy 32 az 47 (\`UnitBuff\`, \`UnitDebuff\`).
const FIRST_DEBUFF_SLOT: u8 = 32;
`,
 `/// Prechod barvy prouzku shora dolu: pocet vodorovnych pruhu (ctyruhelnik rozhrani benilla-wotlk
/// nema barvy rohu).
const FILL_BANDS: usize = 4;
`],
// ---- hodiny debuffu ------------------------------------------------------------------------
[`            color: SWEEP,
            blend: BlendMode::Blend,
            corners: Some([c, pair[0], pair[1], pair[1]]),`,
 `            color: SWEEP,
            corners: Some([c, pair[0], pair[1], pair[1]]),`],
// ---- svet ukazatelu ------------------------------------------------------------------------
[`            &'static Transform,
            Option<&'static ObjectStore>,
        ),
    >,
    centre: Query<'w, 's, (Entity, &'static Transform), With<Embodied>>,
    camera: Query<'w, 's, (&'static Camera, &'static Transform), With<WorldCamera>>,
    window: Query<'w, 's, &'static Window, With<PrimaryWindow>>,
    widescreen: Option<Res<'w, crate::video::Widescreen>>,
    relations: RelationWorld<'w, 's>,
    selection: Res<'w, Selection>,
    hovered: Res<'w, Hovered>,
    time: Res<'w, Time>,`,
 `            &'static Transform,
            Option<&'static ObjectStore>,
            Option<&'static UnitAuras>,
        ),
        Without<SelfPlayer>,
    >,
    centre: Query<'w, 's, (&'static Transform, Option<&'static ObjectStore>), With<SelfPlayer>>,
    camera: Query<'w, 's, (&'static Camera, &'static Transform), With<WorldCamera>>,
    window: Query<'w, 's, &'static Window, With<PrimaryWindow>>,
    factions: Option<Res<'w, Factions>>,
    reputations: Res<'w, Reputations>,
    group: Res<'w, crate::ui_party::GroupState>,
    selection: Res<'w, Selection>,
    hovered: Res<'w, Hovered>,
    time: Res<'w, Time>,
    /// Hodiny, na kterych stoji konec aury ([\`crate::unit_auras::UnitAura::expires_at\`]).
    real: Res<'w, Time<Real>>,`],
// ---- zacatek kresleni ----------------------------------------------------------------------
[`    let Ok((me_entity, me_tf)) = world.centre.single() else {
        ghosts.clear();
        return;
    };
    let Some(cam_viewport) = cam.logical_viewport_size() else {
        return;
    };
    let cam_tf = GlobalTransform::from(*cam_pose);
    let ui = crate::ui_script::UiScreen::of(
        cam_viewport,
        world.widescreen.as_deref().is_none_or(|w| w.0),
    );
    let px = ui.size.y / 1080.0;`,
 `    let Ok((me_tf, me_store)) = world.centre.single() else {
        ghosts.clear();
        return;
    };
    let Some(cam_viewport) = cam.logical_viewport_size() else {
        return;
    };
    let cam_tf = GlobalTransform::from(*cam_pose);
    // Spodni vrstva rozhrani je v px zaberu kamery; kurzor je v px okna (zaber muze byt posunuty).
    let origin = cam.logical_viewport_rect().map_or(Vec2::ZERO, |r| r.min);
    let px = cam_viewport.y / 1080.0;
    let real_now = world.real.elapsed_secs_f64();`],
[`    let rel = world.relations.get();
    let me = world.relations.me();

    let mut bars = Vec::new();
    let mut seen = Vec::new();
    for (entity, net, guid, tf, store) in &world.units {
        if entity == me_entity || !matches!(net.kind, EntityKind::Unit | EntityKind::Player) {
            continue;
        }`,
 `    let mut bars = Vec::new();
    let mut seen = Vec::new();
    for (entity, net, guid, tf, store, unit_auras) in &world.units {
        if !matches!(net.kind, EntityKind::Unit | EntityKind::Player) {
            continue;
        }`],
[`        let unit = world.relations.unit_of(guid.0, store);
        let (attackable, neutral) = me.as_ref().map_or((false, false), |me| {
            let attackable = rel.can_attack(me, &unit);
            let neutral = !attackable
                && !is_player
                && rel.reaction(&unit, me) == benilla_formats::Reaction::Neutral as u8;
            (attackable, neutral)
        });`,
 `        let attackable = can_attack_from_player(
            world.factions.as_deref(),
            &world.reputations,
            &*world.group,
            Some(store),
            me_store,
            is_player,
        );
        // Reakce jednotky k nam: 2 a 3 jsou neutralni (zluty prouzek jako u nameplates).
        let neutral = !attackable
            && !is_player
            && (2..=3).contains(&ring_reaction(
                world.factions.as_deref(),
                &world.reputations,
                &*world.group,
                Some(store),
                me_store,
            ));`],
[`        if let Some(spells) = world.spells.as_deref() {
            for aura in store.0.unit_auras() {
                if (aura.slot >= FIRST_DEBUFF_SLOT) != attackable {
                    continue;
                }`,
 `        if let (Some(spells), Some(table)) = (world.spells.as_deref(), unit_auras) {
            for aura in table.listed() {
                if aura.is_harmful() != attackable {
                    continue;
                }`],
[`                    let elapsed = if attackable {
                        world
                            .aura_times
                            .elapsed(guid.0, aura.slot, aura.spell_id, now)
                    } else {
                        None
                    };`,
 `                    // 3.3.5a posila dobu aury v paketu; radek AD ze serveru je jen zaloha.
                    let elapsed = if !attackable {
                        None
                    } else if aura.duration_ms > 0 {
                        let max = aura.duration_ms as f32 / 1000.0;
                        let remain = (aura.expires_at - real_now) as f32;
                        Some((1.0 - remain / max).clamp(0.0, 1.0))
                    } else {
                        world
                            .aura_times
                            .elapsed(guid.0, aura.slot, aura.spell_id, now)
                    };`],
[`        let Some(screen) =
            crate::ui_pass::project_overlay(cam, &cam_tf, anchor + Vec3::Y * LIFT, cam_viewport)
                .map(|p| ui.point(p))
        else {
            continue;
        };`,
 `        let Some(screen) =
            crate::ui_pass::project_overlay(cam, &cam_tf, anchor + Vec3::Y * LIFT, cam_viewport)
        else {
            continue;
        };`],
// ---- kresleni ------------------------------------------------------------------------------
[`            let a = ui.window_point(Vec2::new(outer.min.x - role, outer.min.y - pad));
            let b = ui.window_point(Vec2::new(outer.max.x, outer.max.y + pad));`,
 `            let a = origin + Vec2::new(outer.min.x - role, outer.min.y - pad);
            let b = origin + Vec2::new(outer.max.x, outer.max.y + pad);`],
[`        let push =
            |quads: &mut UiQuads, rect: Rect, color: [f32; 4], corners: Option<[[f32; 4]; 4]>| {
                if rect.width() > 0.0 && rect.height() > 0.0 {
                    quads.overlays.push(UiQuad {
                        rect,
                        z_key: overlay_z::HD_BARS,
                        color,
                        corner_colors: corners,
                        blend: BlendMode::Blend,
                        ..default()
                    });
                }
            };
        // Okraj (u cile zlaty), podklad, svetly pruh, zivoty s prechodem a leskem nahore.
        push(
            &mut quads,
            outer,
            if bar.lit { LIT_EDGE } else { EDGE },
            None,
        );
        push(&mut quads, inner, BACK, None);
        if bar.ghost > bar.health {
            let r = Rect::new(left + w * bar.health, top, left + w * bar.ghost, top + h);
            push(&mut quads, r, GHOST, None);
        }`,
 `        let push = |quads: &mut UiQuads, rect: Rect, color: [f32; 4]| {
            if rect.width() > 0.0 && rect.height() > 0.0 {
                quads.overlays.push(UiQuad {
                    rect,
                    z_key: overlay_z::HD_BARS,
                    color,
                    ..default()
                });
            }
        };
        // Okraj (u cile zlaty), podklad, svetly pruh, zivoty s prechodem a leskem nahore.
        push(&mut quads, outer, if bar.lit { LIT_EDGE } else { EDGE });
        push(&mut quads, inner, BACK);
        if bar.ghost > bar.health {
            let r = Rect::new(left + w * bar.health, top, left + w * bar.ghost, top + h);
            push(&mut quads, r, GHOST);
        }`],
[`        // Rohy TL, TR, BR, BL.
        push(&mut quads, fill, c(hi), Some([c(hi), c(hi), c(lo), c(lo)]));
        let shine = Rect::new(fill.min.x, top, fill.max.x, top + (h * 0.35).max(1.0));
        push(&mut quads, shine, [1.0, 1.0, 1.0, 0.18], None);`,
 `        // Prechod shora (hi) dolu (lo) ve vodorovnych pruzich.
        for band in 0..FILL_BANDS {
            let t = (band as f32 + 0.5) / FILL_BANDS as f32;
            let mix = [
                hi[0] + (lo[0] - hi[0]) * t,
                hi[1] + (lo[1] - hi[1]) * t,
                hi[2] + (lo[2] - hi[2]) * t,
            ];
            let y0 = top + h * band as f32 / FILL_BANDS as f32;
            let y1 = top + h * (band + 1) as f32 / FILL_BANDS as f32;
            push(&mut quads, Rect::new(fill.min.x, y0, fill.max.x, y1), c(mix));
        }
        let shine = Rect::new(fill.min.x, top, fill.max.x, top + (h * 0.35).max(1.0));
        push(&mut quads, shine, [1.0, 1.0, 1.0, 0.18]);`],
[`                    FontSpec {
                        path: Some(STACK_FONT),
                        height: Some(text_h),
                        outline: Outline::Normal,
                        monochrome: false,
                        spacing: 0.0,
                        shadow_x: 0.0,
                        alpha_gradient: None,
                        non_space_wrap: false,
                        max_lines: 0,
                    },`,
 `                    FontSpec {
                        path: Some(STACK_FONT),
                        height: Some(text_h),
                        outline: Outline::Normal,
                        alpha_gradient: None,
                        spacing: 0.0,
                        wrap: TextWrap::default(),
                    },`],
[`                        border,
                        None,
                    );
                    (ICON_CROP, 1.0 - ICON_CROP)`,
 `                        border,
                    );
                    (ICON_CROP, 1.0 - ICON_CROP)`],
[`                    color: [1.0, 1.0, 1.0, 1.0],
                    blend: BlendMode::Blend,
                    ..default()
                });
            }
        }

        // Ikony aur v rade uprostred nad ukazatelem, kazda s tmavym okrajem.`,
 `                    color: [1.0, 1.0, 1.0, 1.0],
                    ..default()
                });
            }
        }

        // Ikony aur v rade uprostred nad ukazatelem, kazda s tmavym okrajem.`],
[`                EDGE,
                None,
            );
            quads.overlays.push(UiQuad {
                rect: icon,
                z_key: overlay_z::HD_BARS,
                texture: Some(texture.clone()),
                uv: crate::ui_pass::UvRect {
                    corners: [[c0, c0], [c1, c0], [c1, c1], [c0, c1]],
                },
                color: [1.0, 1.0, 1.0, 1.0],
                blend: BlendMode::Blend,
                ..default()
            });`,
 `                EDGE,
            );
            quads.overlays.push(UiQuad {
                rect: icon,
                z_key: overlay_z::HD_BARS,
                texture: Some(texture.clone()),
                uv: crate::ui_pass::UvRect {
                    corners: [[c0, c0], [c1, c0], [c1, c1], [c0, c1]],
                },
                color: [1.0, 1.0, 1.0, 1.0],
                ..default()
            });`],
[`                        FontSpec {
                            path: Some(STACK_FONT),
                            height: Some(height),
                            outline: Outline::Thick,
                            monochrome: false,
                            spacing: 0.0,
                            shadow_x: 0.0,
                            alpha_gradient: None,
                            non_space_wrap: false,
                            max_lines: 0,
                        },`,
 `                        FontSpec {
                            path: Some(STACK_FONT),
                            height: Some(height),
                            outline: Outline::Thick,
                            alpha_gradient: None,
                            spacing: 0.0,
                            wrap: TextWrap::default(),
                        },`],
]);

// ---- zapnuti modulu a radky AD/ER ----------------------------------------------------------
pk('crates/benilla-app/src/hero_defense.rs', [
[`// PREVOD: ukazatele zivotu jeste nejsou prevedene na benilla-wotlk (soubor bars.rs se neprekllada).
// mod bars;
mod cards;
// Klik na ukazatel zivotu = vyber jednotky (target::hover).
// PREVOD: pub(crate) use bars::BarHits;`,
 `mod bars;
mod cards;
// Klik na ukazatel zivotu = vyber jednotky (target::hover).
pub(crate) use bars::BarHits;`],
[`    grid::plugin(app);
    cards::plugin(app);`,
 `    grid::plugin(app);
    bars::plugin(app);
    cards::plugin(app);`],
[`    mut remote_log: ResMut<remote_log::RemoteLog>,
    time: Res<Time>,
) {
    let benilla_protocol::SessionEvent::HdData(text) = ev else {
        return;
    };`,
 `    mut remote_log: ResMut<remote_log::RemoteLog>,
    time: Res<Time>,
    mut aura_times: ResMut<bars::AuraTimes>,
    mut roles: ResMut<bars::EnemyRoles>,
) {
    let benilla_protocol::SessionEvent::HdData(text) = ev else {
        return;
    };
    // Doba debuffu na nepratelich a role nepratel pro ukazatele zivotu (bars.rs).
    if let Some(rest) = text.strip_prefix("AD;") {
        aura_times.read(rest, time.elapsed_secs_f64());
        return;
    }
    if let Some(rest) = text.strip_prefix("ER;") {
        roles.read(rest, time.elapsed_secs_f64());
        return;
    }`],
[`    // PREVOD: radky AD (doby debuffu) a ER (role nepratel) patri ukazatelum zivotu, TG, TGX, TM a
    // HFX varovanim na zemi; dokud nejsou prevedene, zahazuji se, do Lua nepatri.
    if ["AD;", "ER;", "TG;", "TGX;", "TM;", "HFX;"].iter().any(|p| text.starts_with(p)) {`,
 `    // PREVOD: radky TG, TGX, TM a HFX patri varovanim na zemi; dokud nejsou prevedena, zahazuji
    // se, do Lua nepatri.
    if ["TG;", "TGX;", "TM;", "HFX;"].iter().any(|p| text.starts_with(p)) {`],
]);

// ---- klik na ukazatel = vyber jednotky -----------------------------------------------------
pk('crates/benilla-app/src/target/hover.rs', [
[`    // The unit whose plate holds the pointer, as of last frame's plate layout.
    plate_hover: Res<crate::vplates::PlateHover>,
    mut hovered: ResMut<Hovered>,
    mesh_assets: Res<Assets<Mesh>>,`,
 `    // The unit whose plate holds the pointer, as of last frame's plate layout. Hero Defense: with
    // it the health bars over units (\`hero_defense/bars.rs\`), clickable as plates are; tupled to
    // stay under Bevy's limit of 16.
    (plate_hover, bar_hits): (
        Res<crate::vplates::PlateHover>,
        Option<Res<crate::hero_defense::BarHits>>,
    ),
    mut hovered: ResMut<Hovered>,
    mesh_assets: Res<Assets<Mesh>>,`],
]);

pk('crates/benilla-app/src/target/hover.rs', [
[`    let Ok(ray) = camera.viewport_to_world(cam_tf, cursor) else {
        return;
    };
    let (origin, dir) = (ray.origin, *ray.direction);
    let limit = occlusion.distance;
`,
 `    // Hero Defense: ukazatel zivotu nad jednotkou stoji za jednotku (najeti, tooltip i klik ji
    // vyberou), jako nameplate.
    if let Some(entity) = bar_hits.as_deref().and_then(|h| h.at(cursor)) {
        hovered.target = Some(entity);
        hovered.guid = units.get(entity).ok().map(|(g, _)| g.0);
        hovered.distance = 0.0;
        *last_pick = Some(entity);
        return;
    }
    let Ok(ray) = camera.viewport_to_world(cam_tf, cursor) else {
        return;
    };
    let (origin, dir) = (ray.origin, *ray.direction);
    let limit = occlusion.distance;
`],
]);
